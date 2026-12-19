# MatriXLang: a Matrix DSL Compiler to WebAssembly

MatriXLang is a small language for matrix programs. This project is its compiler, written in C++, plus a browser IDE.

```
 MatriXLang source ──► Lexer ──► Parser ──► AST ──► Semantic analysis ──► C++ code generator
                                                    (types + matrix                 │
                                                     dimensions)                    ▼
                                    Browser ◄── WebAssembly + JS loader ◄── Emscripten (em++)
```

A program like this:

```
matrix A = [[1,2],[3,4]];
matrix B = [[2,0],[1,2]];
matrix C = A * B + transpose(A);
print(C);
```

is checked at compile time (2×2 · 2×2 → 2×2, then + 2×2 ✓), translated to C++, compiled to WebAssembly, and run in the browser:

```
5 7
12 12
```

A program with a shape error never runs:

```
Semantic error: Line 3: Matrix multiplication dimension mismatch. Left: 2x2, Right: 1x3 (left cols must equal right rows)
```

---

## Quick start

**Requirements**
- A C++17 compiler (`g++` or `clang++`; on macOS: `xcode-select --install`)
- Node.js 18+
- Emscripten, for the WebAssembly step: `brew install emscripten`

**Run the IDE** (builds everything, starts the server, opens the browser):

```bash
./run.sh
```

Then open http://localhost:4000/web/, pick an example, and click **Run All** (or press Ctrl/Cmd + Enter).

> The **first** WebAssembly compile after installing Emscripten takes 30–60 s, because Emscripten builds and caches its system libraries. Later compiles take about 2–3 s. Do one compile before a demo.

**Or use the compiler from the terminal:**

```bash
make                                              # builds ./matrixlang
./matrixlang samples/complex_expression.mx --tokens    # phase 1: lexer
./matrixlang samples/complex_expression.mx --ast       # phase 2: parser
./matrixlang samples/complex_expression.mx --analyze   # phase 3: semantic analysis + symbol table
./matrixlang samples/complex_expression.mx -o out.cpp  # phase 4: C++ code generation
g++ -std=c++17 out.cpp -o out && ./out                 # run it natively
em++ -O3 out.cpp -o out.html                           # or compile it to WebAssembly yourself
```

**Run the tests:**

```bash
make test        # 28 tests: 13 programs (output checked) + 15 programs that must be rejected
make test-wasm   # the same, plus all 13 programs compiled to WebAssembly and run in Node (41 tests)
```

---

## A 3-minute demo

1. `./run.sh`, load **Advanced: Complex Expression**, click **Run All**. Walk through the panels left to right:
   - **Tokens** (lexer): each token with its line and column;
   - **AST** (parser): `*` sits below `+`, which is how precedence works;
   - **Semantic Analysis**: the symbol table with every matrix's shape;
   - **Generated C++**;
   - **WASM Status**: module size and compile time;
   - **Program Output**: produced by WebAssembly running in the page.
2. Load **Error: multiplication dimension mismatch** and click **Run All**. The compiler rejects 2×2 · 1×3 with a line number and generates no code. That's the point of a DSL: the compiler understands matrices.
3. Load **Advanced: 2D Rotation**: a rotation matrix applied to points, with negative numbers and a chained `R * R * P`.
4. Type your own program, e.g. change a shape and watch the error appear.
5. Optional: `make test-wasm` in a terminal shows all 41 tests passing.

---

## The language

```
// comments start with //
matrix A = [[1, 2], [3, 4]];      // declare a matrix (rows in brackets)
matrix B = transpose(A) * 2;      // expressions
A = A + B;                        // reassign (the shape must stay the same)
matrix s = 5;                     // a scalar stored in a matrix variable is 1x1
print(A);                         // print a matrix
print(2 + 3 * 4);                 // or a number: 14
```

| Operation | Allowed operands | Result shape |
|---|---|---|
| `A + B`, `A - B` | equal shapes | same shape |
| `A + 2`, `2 - A` | matrix and scalar (applied to every element) | shape of A |
| `A * B` | **A's columns = B's rows** (true matrix multiplication) | A.rows × B.cols |
| `2 * A`, `A * 2` | scalar scaling | shape of A |
| `A / 2` | matrix ÷ scalar only (literal `0` is rejected) | shape of A |
| `transpose(A)` | a matrix | A.cols × A.rows |
| `-A` | matrix or scalar | same |

Precedence: `-` (unary) and `transpose()` first, then `*` `/`, then `+` `-`. Binary operators are left-associative (`8 - 3 - 2` = 3). Parentheses override.

**Grammar** (LL(1), parsed by recursive descent):

```
program       → statement* EOF
statement     → 'matrix' IDENT '=' expression ';'
              | IDENT '=' expression ';'
              | 'print' '(' expression ')' ';'
expression    → term ( ('+' | '-') term )*
term          → factor ( ('*' | '/') factor )*
factor        → NUMBER | IDENT | '-' factor
              | 'transpose' '(' expression ')'
              | matrixLiteral | '(' expression ')'
matrixLiteral → '[' row ( ',' row )* ']'
row           → '[' number ( ',' number )* ']'
number        → '-'? NUMBER
```

**Errors the compiler catches:**
- **Lexical:** unexpected characters.
- **Syntax:** missing `;`, bad expressions, jagged or empty matrix literals.
- **Semantic:**
  - undefined variables and redeclarations;
  - shape mismatches in `+ - *` and in reassignment;
  - scalar ÷ matrix, matrix ÷ matrix and division by a literal zero;
  - transpose of a scalar.

All semantic errors are reported in one run, and one mistake produces one message.

---

## How it works

| Phase | File | What it does |
|---|---|---|
| Lexer | `src/lexer.cpp` | Hand-written scanner: characters → tokens (18 types) with line/column. Skips whitespace and `//` comments; keywords are recognised after reading a whole word (maximal munch). |
| Parser | `src/parser.cpp` | Recursive descent, one function per grammar rule. Precedence comes from the grammar levels (`expression → term → factor`); loops make operators left-associative. Builds the AST. |
| AST | `include/ast.hpp` | Node classes (`MatrixDeclaration`, `BinaryOp`, `UnaryOp`, `MatrixLiteral`…) owned by `std::unique_ptr`. |
| Semantic analysis | `src/semantic.cpp` | Symbol table (`unordered_map`) and a type system where a matrix's **shape is part of its type**. It computes each node's type bottom-up and checks the rules in the table above. |
| Code generation | `src/codegen.cpp` | Walks the AST and writes C++: a `Matrix` type, helper functions (`add`, `mul`, `transpose`…), operator overloads so `A * B` maps directly, and `main()`. Numbers are written so that they read back exactly. |
| Driver | `src/main.cpp` | Command-line interface; `--tokens`, `--ast` and `--analyze` stop after each phase. |
| Server | `server/index.js` | Express. Runs `./matrixlang`, then `em++`, using `execFile` (no shell), one working directory per request, timeouts, and cleanup of old builds. |
| IDE | `web/` | Shows every phase. Loads the compiled ES module with `import()` and runs `main` with `callMain`; the program's `cout` is captured through Emscripten's `print` hook. |

**Why generate C++ instead of WebAssembly directly?** Emitting Wasm directly means hand-writing a stack-machine code generator, a memory layout for matrices and an I/O bridge to JavaScript. Emitting C++ reuses Clang/LLVM's optimiser (`-O3`) and Emscripten's runtime (`malloc`, `iostream` → browser), and lets every generated program be tested natively with `g++` first.

**Generated C++** for the example above (after the helper functions):

```cpp
int main() {
  Matrix A = Matrix{{1.0, 2.0}, {3.0, 4.0}};
  Matrix B = Matrix{{2.0, 0.0}, {1.0, 2.0}};
  Matrix C = ((A * B) + transpose(A));
  printMatrix(C);
  return 0;
}
```

**Emscripten flags used by the server:**

| Flag | Purpose |
|---|---|
| `-O3` | full optimisation |
| `-sMODULARIZE=1` `-sEXPORT_ES6=1` | output is an ES module exporting a factory; every run gets a fresh instance |
| `-sINVOKE_RUN=0` `-sEXPORTED_RUNTIME_METHODS=callMain` | `main` runs only when the IDE calls it (exactly once per click) |
| `-sEXIT_RUNTIME=1` | flush output and shut down when `main` returns |
| `-sENVIRONMENT=web` | browser-only loader (smaller) |

---

## Project structure

```
compiler project/
├── run.sh                  one-command demo launcher
├── Makefile                make / make test / make test-wasm
├── include/                headers: lexer, ast, parser, semantic, codegen
├── src/                    compiler sources (~1,600 lines of C++ in total with headers)
├── samples/                8 example programs + expected/ outputs
├── tests/
│   ├── run_tests.sh        test runner
│   ├── programs/           5 edge-case programs + expected/ outputs
│   └── errors/             15 programs that must be rejected (first line = expected message)
├── server/                 Express server (index.js, package.json)
└── web/                    IDE: index.html, ide.js, style.css (compiled modules go to web/output/)
```

---

## Limitations and next steps

- **The language is straight-line code:** no loops, conditionals, functions or input. That's why every shape can be checked at compile time. Loops would need runtime shape checks where shapes aren't static.
- **Matrices are `vector<vector<double>>`:** simple, but not contiguous in memory. A flat row-major array, an i-k-j loop order and Wasm SIMD would make large multiplications much faster.
- **No compiler-level optimisations yet.** Ideas that only a matrix-aware compiler can do:
  - matrix-chain ordering (dynamic programming over the known shapes);
  - `transpose(transpose(A))` → `A`;
  - constant folding;
  - fusing expressions to avoid temporaries.
- **The parser stops at the first syntax error.** Panic-mode recovery (skip to `;`) would report them all.
- **The server is for local use.** Exposing it publicly would need sandboxed compiles (containers with CPU and memory limits), rate limiting and caching by source hash.

## Changes from the original (Nov 2025) version

Fixed after re-testing the original code:
- **Negative numbers.** `[[-1, 2]]` and unary minus (`-A`) were syntax errors.
- **Four programs passed semantic analysis but produced C++ that did not compile:**
  - scalar variables (`matrix s = 5;`);
  - redeclaring a variable;
  - assigning a scalar to a matrix variable;
  - variable names that are C++ keywords (`int`, `class`…).
- **Precision.** Number literals were written with 10 fixed decimals, so `0.00000000001` became `0`.
- **Error messages.**
  - One mistake no longer produces several messages.
  - Operator errors point at the operator.
  - Syntax errors name the token that was found.
  - Division by a literal zero is reported.
- **Toolchain and IDE.**
  - The header and source of `Parser::peek` disagreed, which broke the build.
  - The server now uses `em++`, because newer Emscripten links the C++ standard library only through `em++`.
  - The IDE shows the compiler's real error messages, its Parse button works, and `main` runs exactly once per click.
  - The original README's expected output for the main example was wrong (`8 4 / 14 8`; the correct result is `5 7 / 12 12`).
- **Added:**
  - a full AST printer and the symbol table in `--analyze`;
  - English messages;
  - the automated test suite (41 tests, including WebAssembly);
  - `run.sh`, Run All and error examples in the IDE.
