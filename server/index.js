// MatriXLang web server
// Serves the browser IDE and runs the two compilers on request:
//   MatriXLang source --(./matrixlang)--> C++ --(emcc)--> WebAssembly + JS loader
const express = require('express');
const { execFile } = require('child_process');
const fs = require('fs');
const fsp = fs.promises;
const path = require('path');

const app = express();
const PORT = process.env.PORT || 4000;
const ROOT = path.join(__dirname, '..');
const WEB_DIR = path.join(ROOT, 'web');
const WORK_DIR = path.join(WEB_DIR, 'output');
const COMPILER_PATH = path.join(ROOT, 'matrixlang');
// em++ (not emcc): newer Emscripten links the C++ standard library (iostream, vector) only via em++
const EMCC = process.env.EMCC_PATH || 'em++';

const COMPILER_TIMEOUT_MS = 10_000;
// The very first em++ run builds Emscripten's system libraries, which can take a few minutes
const EMCC_TIMEOUT_MS = 300_000;
const OUTPUT_MAX_AGE_MS = 60 * 60 * 1000; // delete compiled modules older than 1 hour

fs.mkdirSync(WORK_DIR, { recursive: true });

app.use('/api', express.text({ type: '*/*', limit: '200kb' }));
app.use('/web', express.static(WEB_DIR));
app.use('/output', express.static(WORK_DIR));
app.get('/', (req, res) => res.redirect('/web/'));

// Unique id per request, so concurrent compiles never share files
const makeId = () => Date.now().toString(36) + Math.random().toString(36).slice(2, 8);

// Runs a program without a shell (no shell injection) and never throws:
// resolves to { ok, code, stdout, stderr }
function run(file, args, timeout) {
    return new Promise((resolve) => {
        execFile(file, args, { cwd: ROOT, timeout, maxBuffer: 10 * 1024 * 1024 }, (err, stdout, stderr) => {
            if (err && err.code === 'ENOENT') {
                resolve({ ok: false, code: -1, stdout: '', stderr: `${file} not found` });
            } else if (err && err.killed) {
                resolve({ ok: false, code: -1, stdout, stderr: `${path.basename(file)} timed out` });
            } else {
                resolve({ ok: !err, code: err ? err.code : 0, stdout, stderr });
            }
        });
    });
}

// The compiler prints "Lexical error ...", "Syntax error ..." or "Semantic error ..." to stderr
function stageOf(message) {
    if (message.startsWith('Lexical')) return 'lexical';
    if (message.startsWith('Syntax')) return 'syntax';
    if (message.startsWith('Semantic')) return 'semantic';
    return 'compiler';
}

function readSource(req) {
    const source = (req.body || '').toString();
    return source.trim() ? source : null;
}

// Runs the front end: tokens, AST and semantic analysis. Each step is shown in the IDE,
// even when a later step fails.
async function analyze(inputFile) {
    const tokens = await run(COMPILER_PATH, [inputFile, '--tokens'], COMPILER_TIMEOUT_MS);
    const ast = await run(COMPILER_PATH, [inputFile, '--ast'], COMPILER_TIMEOUT_MS);
    const analysis = await run(COMPILER_PATH, [inputFile, '--analyze'], COMPILER_TIMEOUT_MS);

    const result = {
        tokens: tokens.stdout,
        ast: ast.ok ? ast.stdout : '',
        analysis: analysis.stdout,
    };
    if (!ast.ok) {
        const message = (ast.stderr || ast.stdout).trim();
        return { ...result, ok: false, stage: stageOf(message), error: message };
    }
    if (!analysis.ok) {
        const errors = analysis.stdout.split('\n').filter((l) => l.startsWith('Error: '));
        return { ...result, ok: false, stage: 'semantic', error: errors.join('\n') || analysis.stdout };
    }
    return { ...result, ok: true };
}

async function generateCpp(inputFile, cppFile) {
    const gen = await run(COMPILER_PATH, [inputFile, '-o', cppFile], COMPILER_TIMEOUT_MS);
    if (!gen.ok) {
        const message = (gen.stderr || gen.stdout).trim();
        return { ok: false, stage: stageOf(message), error: message };
    }
    return { ok: true, cpp: await fsp.readFile(cppFile, 'utf8') };
}

async function withSourceFile(source, fn) {
    const id = makeId();
    const inputFile = path.join(WORK_DIR, `${id}.mx`);
    await fsp.writeFile(inputFile, source);
    try {
        return await fn(id, inputFile);
    } finally {
        fsp.unlink(inputFile).catch(() => {});
    }
}

// Parse button: tokens + AST + semantic analysis
app.post('/api/analyze', async (req, res) => {
    const source = readSource(req);
    if (!source) return res.json({ ok: false, stage: 'input', error: 'Source is empty' });
    res.json(await withSourceFile(source, (id, inputFile) => analyze(inputFile)));
});

// Generate C++ button: everything above + the generated C++
app.post('/api/generate', async (req, res) => {
    const source = readSource(req);
    if (!source) return res.json({ ok: false, stage: 'input', error: 'Source is empty' });

    res.json(await withSourceFile(source, async (id, inputFile) => {
        const front = await analyze(inputFile);
        if (!front.ok) return front;
        const cppFile = path.join(WORK_DIR, `${id}.cpp`);
        const gen = await generateCpp(inputFile, cppFile);
        fsp.unlink(cppFile).catch(() => {});
        return { ...front, ...gen };
    }));
});

// Compile to WASM button: MatriXLang -> C++ -> WebAssembly
app.post('/api/compile-wasm', async (req, res) => {
    const source = readSource(req);
    if (!source) return res.json({ ok: false, stage: 'input', error: 'Source is empty' });
    cleanOldOutputs();

    res.json(await withSourceFile(source, async (id, inputFile) => {
        const cppFile = path.join(WORK_DIR, `${id}.cpp`);
        const gen = await generateCpp(inputFile, cppFile);
        if (!gen.ok) return gen;

        const outDir = path.join(WORK_DIR, id);
        await fsp.mkdir(outDir, { recursive: true });
        const started = Date.now();
        const emcc = await run(EMCC, [
            cppFile,
            '-O3',
            '-sMODULARIZE=1',                       // output is a factory function, one fresh instance per run
            '-sEXPORT_ES6=1',                       // ...exported as an ES module, loaded with import()
            '-sEXPORT_NAME=createMatrixProgram',
            '-sENVIRONMENT=web',
            '-sINVOKE_RUN=0',                       // don't run main() on load...
            '-sEXPORTED_RUNTIME_METHODS=callMain',  // ...the IDE calls it explicitly, exactly once
            '-sEXIT_RUNTIME=1',                     // flush output and shut down when main() returns
            '-o', path.join(outDir, 'program.js'),
        ], EMCC_TIMEOUT_MS);
        fsp.unlink(cppFile).catch(() => {});

        if (!emcc.ok) {
            return { ok: false, stage: 'emcc', error: (emcc.stderr || emcc.stdout).trim() };
        }
        const wasmStat = await fsp.stat(path.join(outDir, 'program.wasm'));
        const jsStat = await fsp.stat(path.join(outDir, 'program.js'));
        return {
            ok: true,
            url: `/output/${id}/program.js`,
            wasmSize: wasmStat.size,
            jsSize: jsStat.size,
            compileMs: Date.now() - started,
        };
    }));
});

// Reports whether Emscripten is installed, so the IDE can say so up front
app.get('/api/health', async (req, res) => {
    const version = await run(EMCC, ['--version'], 30_000);
    const compiler = fs.existsSync(COMPILER_PATH);
    res.json({
        ok: true,
        compiler,
        emcc: version.ok ? version.stdout.split('\n')[0] : null,
    });
});

async function cleanOldOutputs() {
    try {
        for (const entry of await fsp.readdir(WORK_DIR, { withFileTypes: true })) {
            const full = path.join(WORK_DIR, entry.name);
            const { mtimeMs } = await fsp.stat(full);
            if (Date.now() - mtimeMs > OUTPUT_MAX_AGE_MS) {
                await fsp.rm(full, { recursive: true, force: true });
            }
        }
    } catch (err) {
        console.error('cleanup failed:', err.message);
    }
}

if (!fs.existsSync(COMPILER_PATH)) {
    console.error(`Compiler binary not found at ${COMPILER_PATH}. Run "make" in the project folder first.`);
    process.exit(1);
}

app.listen(PORT, () => {
    console.log(`MatriXLang IDE running at http://localhost:${PORT}/web/`);
});
