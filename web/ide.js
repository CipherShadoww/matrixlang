// MatriXLang web IDE: sends the source to the server, shows every compiler phase,
// then loads the compiled WebAssembly module and runs it in the browser.
let currentModuleUrl = null;

const sourceEl = document.getElementById('source');
const tokensView = document.getElementById('tokensView');
const astView = document.getElementById('astView');
const semanticView = document.getElementById('semanticView');
const cppView = document.getElementById('cppView');
const wasmView = document.getElementById('wasmView');
const outputView = document.getElementById('outputView');

const runAllBtn = document.getElementById('runAllBtn');
const parseBtn = document.getElementById('parseBtn');
const generateBtn = document.getElementById('generateBtn');
const compileBtn = document.getElementById('compileBtn');
const runBtn = document.getElementById('runBtn');
const loadExampleBtn = document.getElementById('loadExampleBtn');
const exampleSelect = document.getElementById('exampleSelect');

const PLACEHOLDERS = [
    [tokensView, 'Tokens will appear here'],
    [astView, 'AST will appear here'],
    [semanticView, 'Semantic analysis results will appear here'],
    [cppView, 'Generated C++ will appear here'],
    [outputView, 'Program output will appear here'],
];

function show(view, text, isError = false) {
    view.textContent = text;
    view.classList.toggle('error', isError);
}

function resetViews() {
    for (const [view, text] of PLACEHOLDERS) show(view, text);
    currentModuleUrl = null;
    runBtn.disabled = true;
}

async function post(url) {
    const source = sourceEl.value;
    if (!source.trim()) throw new Error('Please enter some MatriXLang code');
    const response = await fetch(url, {
        method: 'POST',
        headers: { 'Content-Type': 'text/plain' },
        body: source,
    });
    return response.json();
}

async function withButton(button, busyText, fn) {
    const label = button.textContent;
    button.disabled = true;
    button.textContent = busyText;
    try {
        return await fn();
    } catch (error) {
        show(outputView, error.message, true);
        return false;
    } finally {
        button.disabled = false;
        button.textContent = label;
    }
}

// Fills the Tokens / AST / Semantic panels from a server result
function showFrontEnd(result) {
    if (result.tokens) show(tokensView, result.tokens);
    show(astView, result.ast || '(no AST: the program did not parse)', !result.ast);

    if (result.ok) {
        show(semanticView, result.analysis || 'Semantic analysis: PASSED');
    } else {
        const stage = { lexical: 'Lexical error', syntax: 'Syntax error', semantic: 'Semantic analysis: FAILED' }[result.stage] || 'Error';
        show(semanticView, `${stage}\n\n${result.error}`, true);
        show(cppView, 'No C++ generated: fix the errors first.', true);
        show(outputView, result.error, true);
    }
}

async function parse() {
    const result = await post('/api/analyze');
    showFrontEnd(result);
    return result.ok;
}

async function generate() {
    const result = await post('/api/generate');
    showFrontEnd(result);
    if (result.ok) {
        show(cppView, result.cpp);
        // The helper functions come first; scroll to main(), which holds the translated program
        cppView.scrollTop = cppView.scrollHeight;
    } else {
        show(wasmView, 'Not compiled: the program has errors (see Semantic Analysis).', true);
    }
    return result.ok;
}

async function compile() {
    show(wasmView, 'Compiling C++ to WebAssembly with Emscripten...\n(the very first compile can take a few minutes)');
    const result = await post('/api/compile-wasm');
    if (!result.ok) {
        currentModuleUrl = null;
        runBtn.disabled = true;
        show(wasmView, `Compilation failed (${result.stage})\n\n${result.error}`, true);
        return false;
    }
    currentModuleUrl = result.url;
    runBtn.disabled = false;
    show(wasmView,
        'WebAssembly module ready\n\n' +
        `program.wasm : ${result.wasmSize.toLocaleString()} bytes\n` +
        `program.js   : ${result.jsSize.toLocaleString()} bytes (Emscripten loader)\n` +
        `emcc time    : ${result.compileMs} ms\n` +
        `URL          : ${result.url}\n\n` +
        'Click "Run WASM" to execute it in this browser tab.');
    return true;
}

async function runWasm() {
    if (!currentModuleUrl) {
        show(outputView, 'Compile to WASM first.', true);
        return false;
    }
    const lines = [];
    const append = (text) => {
        lines.push(text);
        show(outputView, lines.join('\n'));
    };

    // The module is an ES6 module whose default export is a factory (MODULARIZE=1).
    // Each call creates a fresh instance; print/printErr receive the program's stdout/stderr.
    const { default: createMatrixProgram } = await import(currentModuleUrl);
    const started = performance.now();
    const program = await createMatrixProgram({
        print: append,
        printErr: (text) => append('stderr: ' + text),
    });
    program.callMain([]);  // built with INVOKE_RUN=0, so main() runs here, exactly once
    const ms = (performance.now() - started).toFixed(1);
    if (lines.length === 0) append('(the program printed nothing)');
    wasmView.textContent += `\n\nLast run: instantiated and executed in ${ms} ms`;
    return true;
}

parseBtn.addEventListener('click', () => withButton(parseBtn, 'Parsing...', parse));
generateBtn.addEventListener('click', () => withButton(generateBtn, 'Generating...', generate));
compileBtn.addEventListener('click', () => withButton(compileBtn, 'Compiling...', async () => {
    return (await generate()) && compile();
}));
runBtn.addEventListener('click', () => withButton(runBtn, 'Running...', runWasm));

// One click for a demo: every phase, then run the program
runAllBtn.addEventListener('click', () => withButton(runAllBtn, 'Running...', async () => {
    resetViews();
    return (await generate()) && (await compile()) && runWasm();
}));

// Ctrl/Cmd + Enter = Run All
sourceEl.addEventListener('keydown', (e) => {
    if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) runAllBtn.click();
});

// Any edit makes the compiled module stale
sourceEl.addEventListener('input', () => {
    currentModuleUrl = null;
    runBtn.disabled = true;
});

const examples = {
    basic_addition: `// Basic: Matrix Addition
matrix A = [[1,2],[3,4]];
matrix B = [[5,6],[7,8]];
matrix C = A + B;
print(C);`,
    scalar_multiplication: `// Basic: Scalar Multiplication
matrix M = [[1,2],[3,4]];
matrix N = 2 * M;
print(N);`,
    matrix_multiplication: `// Intermediate: Matrix Multiplication (rows x columns, not element-wise)
matrix A = [[1,2],[3,4]];
matrix B = [[2,0],[1,2]];
matrix C = A * B;
print(C);`,
    transpose_operation: `// Intermediate: Transpose (2x3 becomes 3x2)
matrix A = [[1,2,3],[4,5,6]];
matrix B = transpose(A);
print(B);`,
    complex_expression: `// Advanced: precedence (* before +) and transpose
matrix A = [[1,2],[3,4]];
matrix B = [[2,0],[1,2]];
matrix C = A * B + transpose(A);
print(C);`,
    mixed_operations: `// Advanced: scalar and matrix operations combined
matrix A = [[1,2],[3,4]];
matrix B = [[2,1],[1,2]];
matrix C = 3 * A + B - 1;
print(C);`,
    rotation: `// Rotate three points by 90 degrees counter-clockwise.
// Each column of P is a point (x, y): (1,0), (0,1), (2,2)
matrix R = [[0, -1], [1, 0]];
matrix P = [[1, 0, 2], [0, 1, 2]];
matrix Q = R * P;
print(Q);
// Rotating twice (180 degrees) negates every point
print(R * R * P);`,
    error_mul_dims: `// A is 2x2 and B is 1x3: A's columns (2) must equal B's rows (1)
matrix A = [[1,2],[3,4]];
matrix B = [[1,2,3]];
matrix C = A * B;
print(C);`,
    error_add_dims: `// Addition needs equal shapes: 2x2 + 2x3 is rejected at compile time
matrix A = [[1,2],[3,4]];
matrix B = [[1,2,3],[4,5,6]];
matrix C = A + B;`,
    error_undefined: `// X and Y were never declared; every error is reported, not just the first
matrix A = [[1,2],[3,4]];
matrix C = A + X;
print(Y);`,
    error_syntax: `// Missing semicolon after the first statement
matrix A = [[1,2],[3,4]]
print(A);`,
};

loadExampleBtn.addEventListener('click', () => {
    const code = examples[exampleSelect.value];
    if (code) {
        sourceEl.value = code;
        resetViews();
        show(wasmView, 'Click "Run All" (or Ctrl/Cmd + Enter) to compile and run.');
    }
});

// On load: check the toolchain so a missing Emscripten is obvious before the demo
document.addEventListener('DOMContentLoaded', async () => {
    resetViews();
    try {
        const health = await (await fetch('/api/health')).json();
        show(wasmView, health.emcc
            ? `Ready. Emscripten: ${health.emcc}\n\nClick "Run All" (or Ctrl/Cmd + Enter).`
            : 'Emscripten (emcc) was not found on the server.\n"Parse" and "Generate C++" work; "Compile to WASM" needs emcc (see README).',
            !health.emcc);
    } catch {
        show(wasmView, 'Server not reachable. Start it with: cd server && node index.js', true);
    }
});
