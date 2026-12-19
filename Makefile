CXX = g++
CXXFLAGS = -std=c++17 -Iinclude -O2 -Wall
SRC = src/lexer.cpp src/parser.cpp src/semantic.cpp src/codegen.cpp src/main.cpp
HDR = $(wildcard include/*.hpp)
OUT = matrixlang

all: $(OUT)

$(OUT): $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT)

# Native tests: compile every program, build the C++, run, compare with expected output
test: $(OUT)
	./tests/run_tests.sh

# Same, plus compile every program to WebAssembly and run it in Node (needs Emscripten)
test-wasm: $(OUT)
	./tests/run_tests.sh --wasm

clean:
	rm -f $(OUT) output.cpp

.PHONY: all test test-wasm clean
