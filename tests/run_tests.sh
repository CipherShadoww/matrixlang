#!/usr/bin/env bash
# MatriXLang test suite
#
#   tests/run_tests.sh          native tests: MatriXLang -> C++ -> g++ -> run -> compare output
#   tests/run_tests.sh --wasm   also compiles every program to WebAssembly (em++) and runs it in Node
#
# 1. Programs (samples/ and tests/programs/) must compile, the generated C++ must build with
#    -Wall -Wextra -Werror, and the output must match the .out file in expected/.
# 2. Error programs (tests/errors/) must be rejected, and the message must contain the text
#    given on their first line: "// EXPECT: <text>".
set -u
cd "$(dirname "$0")/.."

WASM=0
[ "${1:-}" = "--wasm" ] && WASM=1

CXX="${CXX:-g++}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
pass=0
fail=0

ok()   { pass=$((pass + 1)); printf '  \033[32mPASS\033[0m  %s\n' "$1"; }
bad()  { fail=$((fail + 1)); printf '  \033[31mFAIL\033[0m  %s\n' "$1"; [ -n "${2:-}" ] && printf '%s\n' "$2" | sed 's/^/        /'; }

make -s || { echo "build failed"; exit 1; }

echo "Programs (compile, build the C++ with -Werror, run, compare output)"
for src in samples/*.mx tests/programs/*.mx; do
    name="$(basename "$src" .mx)"
    expected="$(dirname "$src")/expected/$name.out"
    if ! ./matrixlang "$src" -o "$TMP/$name.cpp" > /dev/null 2> "$TMP/err"; then
        bad "$src" "compiler rejected it: $(cat "$TMP/err")"; continue
    fi
    if ! "$CXX" -std=c++17 -Wall -Wextra -Werror "$TMP/$name.cpp" -o "$TMP/$name" 2> "$TMP/err"; then
        bad "$src" "generated C++ does not compile: $(head -5 "$TMP/err")"; continue
    fi
    "$TMP/$name" > "$TMP/$name.out"
    if diff -u "$expected" "$TMP/$name.out" > "$TMP/diff"; then ok "$src"; else bad "$src" "$(cat "$TMP/diff")"; fi
done

echo
echo "Errors (must be rejected with the expected message)"
for src in tests/errors/*.mx; do
    want="$(head -1 "$src" | sed 's|^// EXPECT: ||')"
    if ./matrixlang "$src" -o "$TMP/x.cpp" > "$TMP/out" 2> "$TMP/err"; then
        bad "$src" "was accepted, but should fail with: $want"
    elif grep -qF -- "$want" "$TMP/err"; then
        ok "$src"
    else
        bad "$src" "expected: $want
got:      $(cat "$TMP/err")"
    fi
done

if [ "$WASM" = 1 ]; then
    echo
    if ! command -v em++ > /dev/null; then
        bad "WebAssembly" "em++ not found (install Emscripten: brew install emscripten)"
    else
        echo "WebAssembly (em++ -> .wasm, run in Node, compare output)"
        for src in samples/*.mx tests/programs/*.mx; do
            name="$(basename "$src" .mx)"
            expected="$(dirname "$src")/expected/$name.out"
            ./matrixlang "$src" -o "$TMP/$name.cpp" > /dev/null 2>&1
            if ! em++ -O3 -sENVIRONMENT=node -sEXIT_RUNTIME=1 "$TMP/$name.cpp" -o "$TMP/$name.js" 2> "$TMP/err"; then
                bad "$src (wasm)" "$(tail -5 "$TMP/err")"; continue
            fi
            node "$TMP/$name.js" > "$TMP/$name.wasm.out"
            if diff -u "$expected" "$TMP/$name.wasm.out" > "$TMP/diff"; then ok "$src (wasm)"; else bad "$src (wasm)" "$(cat "$TMP/diff")"; fi
        done
    fi
fi

echo
echo "$pass passed, $fail failed"
[ "$fail" = 0 ]
