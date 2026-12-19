#!/usr/bin/env bash
# One command for the demo: build the compiler, install the server, start the IDE, open the browser.
set -e
cd "$(dirname "$0")"

echo "1/3  Building the MatriXLang compiler..."
make -s

echo "2/3  Installing server dependencies..."
[ -d server/node_modules ] || (cd server && npm install --no-audit --no-fund --silent)

if command -v em++ > /dev/null; then
    echo "     Emscripten found: $(em++ --version | head -1)"
else
    echo "     WARNING: Emscripten (em++) not found. Parse / Generate C++ work; Compile to WASM needs: brew install emscripten"
fi

echo "3/3  Starting the IDE at http://localhost:4000/web/  (Ctrl+C to stop)"
[ -n "${NO_OPEN:-}" ] || (sleep 1 && open "http://localhost:4000/web/" 2>/dev/null || true) &
cd server && exec node index.js
