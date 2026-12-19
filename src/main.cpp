#include "../include/lexer.hpp"
#include "../include/parser.hpp"
#include "../include/semantic.hpp"
#include "../include/codegen.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>
using namespace std;

// Command-line driver: runs the compiler phases in order and can stop after any of them
string readFile(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: cannot open file " << filename << endl;
        exit(1);
    }
    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void printTokens(const vector<Token>& tokens) {
    for (const auto& token : tokens) {
        string typeStr;
        switch (token.type) {
            case TokenType::MATRIX: typeStr = "MATRIX"; break;
            case TokenType::PRINT: typeStr = "PRINT"; break;
            case TokenType::TRANSPOSE: typeStr = "TRANSPOSE"; break;
            case TokenType::IDENTIFIER: typeStr = "IDENTIFIER"; break;
            case TokenType::NUMBER: typeStr = "NUMBER"; break;
            case TokenType::PLUS: typeStr = "PLUS"; break;
            case TokenType::MINUS: typeStr = "MINUS"; break;
            case TokenType::MULTIPLY: typeStr = "MULTIPLY"; break;
            case TokenType::DIVIDE: typeStr = "DIVIDE"; break;
            case TokenType::ASSIGN: typeStr = "ASSIGN"; break;
            case TokenType::SEMICOLON: typeStr = "SEMICOLON"; break;
            case TokenType::COMMA: typeStr = "COMMA"; break;
            case TokenType::LBRACKET: typeStr = "LBRACKET"; break;
            case TokenType::RBRACKET: typeStr = "RBRACKET"; break;
            case TokenType::LPAREN: typeStr = "LPAREN"; break;
            case TokenType::RPAREN: typeStr = "RPAREN"; break;
            case TokenType::END_OF_FILE: typeStr = "END_OF_FILE"; break;
            case TokenType::ERROR: typeStr = "ERROR"; break;
        }
        cout << typeStr << "(" << token.value << ") [" << token.line << ":" << token.column << "]" << endl;
    }
}

string opName(TokenType op) {
    switch (op) {
        case TokenType::PLUS: return "+";
        case TokenType::MINUS: return "-";
        case TokenType::MULTIPLY: return "*";
        case TokenType::DIVIDE: return "/";
        case TokenType::TRANSPOSE: return "transpose";
        default: return "?";
    }
}

string formatValue(double v) {
    ostringstream ss;
    ss << v;
    return ss.str();
}

// Prints one expression subtree; prefix carries the tree lines drawn so far
void printExpr(Expression* expr, const string& prefix, bool last) {
    cout << prefix << (last ? "└── " : "├── ");
    string child = prefix + (last ? "    " : "│   ");

    if (auto* num = dynamic_cast<NumberLiteral*>(expr)) {
        cout << "Number " << formatValue(num->value) << endl;
    } else if (auto* id = dynamic_cast<Identifier*>(expr)) {
        cout << "Identifier " << id->name << endl;
    } else if (auto* m = dynamic_cast<MatrixLiteral*>(expr)) {
        cout << "MatrixLiteral " << m->rows << "x" << m->cols << " [";
        for (size_t i = 0; i < m->values.size(); ++i) {
            cout << (i ? ", [" : "[");
            for (size_t j = 0; j < m->values[i].size(); ++j) {
                cout << (j ? ", " : "") << formatValue(m->values[i][j]);
            }
            cout << "]";
        }
        cout << "]" << endl;
    } else if (auto* bin = dynamic_cast<BinaryOp*>(expr)) {
        cout << "BinaryOp " << opName(bin->op) << endl;
        printExpr(bin->left.get(), child, false);
        printExpr(bin->right.get(), child, true);
    } else if (auto* un = dynamic_cast<UnaryOp*>(expr)) {
        cout << "UnaryOp " << (un->op == TokenType::MINUS ? "negate" : opName(un->op)) << endl;
        printExpr(un->operand.get(), child, true);
    }
}

void printAST(Program* program) {
    cout << "Program" << endl;
    for (size_t i = 0; i < program->statements.size(); ++i) {
        Statement* stmt = program->statements[i].get();
        bool last = (i + 1 == program->statements.size());
        string child = last ? "    " : "│   ";
        cout << (last ? "└── " : "├── ");
        if (auto* decl = dynamic_cast<MatrixDeclaration*>(stmt)) {
            cout << "MatrixDeclaration " << decl->name << endl;
            printExpr(decl->value.get(), child, true);
        } else if (auto* assign = dynamic_cast<AssignmentStatement*>(stmt)) {
            cout << "Assignment " << assign->name << endl;
            printExpr(assign->value.get(), child, true);
        } else if (auto* print = dynamic_cast<PrintStatement*>(stmt)) {
            cout << "Print" << endl;
            printExpr(print->expr.get(), child, true);
        }
    }
}

void printUsage(const char* prog) {
    cout << "MatriXLang compiler\n\n"
         << "Usage: " << prog << " <input.mx> [options]\n\n"
         << "  -o <file>    write the generated C++ to <file> (default: output.cpp)\n"
         << "  --tokens     stop after lexing and print the tokens\n"
         << "  --ast        stop after parsing and print the syntax tree\n"
         << "  --analyze    stop after semantic analysis and print the result\n"
         << "  -h, --help   show this help\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    string first = argv[1];
    if (first == "-h" || first == "--help") {
        printUsage(argv[0]);
        return 0;
    }
    string inputFile = argv[1];
    string outputFile;
    bool showTokens = false;
    bool showAST = false;
    bool analyze = false;
    bool generateCode = true;
    for (int i = 2; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "-o" && i + 1 < argc) {
            outputFile = argv[++i];
        } else if (arg == "--tokens") {
            showTokens = true;
            generateCode = false;
        } else if (arg == "--ast") {
            showAST = true;
            generateCode = false;
        } else if (arg == "--analyze") {
            analyze = true;
            generateCode = false;
        }
    }
    if (generateCode && outputFile.empty()) {
        outputFile = "output.cpp";
    }
    string source = readFile(inputFile);
    Lexer lexer(source);
    vector<Token> tokens = lexer.tokenize();
    if (showTokens) {
        printTokens(tokens);
        return 0;
    }
    for (const auto& token : tokens) {
        if (token.type == TokenType::ERROR) {
            cerr << "Lexical error at line " << token.line << ", column " << token.column
                 << ": " << token.value << endl;
            return 1;
        }
    }
    Parser parser(tokens);
    unique_ptr<Program> program;
    try {
        program = parser.parse();
    } catch (const exception& e) {
        cerr << "Syntax error: " << e.what() << endl;
        return 1;
    }
    if (showAST) {
        printAST(program.get());
        return 0;
    }
    SemanticAnalyzer analyzer;
    SemanticResult result = analyzer.analyze(program);
    if (analyze) {
        cout << "Semantic analysis: " << (result.success ? "PASSED" : "FAILED") << endl;
        for (const auto& error : result.errors) {
            cout << "Error: " << error << endl;
        }
        for (const auto& warning : result.warnings) {
            cout << "Note: " << warning << endl;
        }
        if (result.success) {
            // Symbol table, in declaration order
            vector<pair<string, SymbolInfo>> symbols(analyzer.getSymbols().begin(),
                                                     analyzer.getSymbols().end());
            sort(symbols.begin(), symbols.end(), [](const auto& a, const auto& b) {
                return a.second.line != b.second.line ? a.second.line < b.second.line
                                                      : a.second.column < b.second.column;
            });
            cout << "\nSymbol table:" << endl;
            for (const auto& [name, info] : symbols) {
                cout << "  " << name << " : matrix " << info.matrixType.rows << "x"
                     << info.matrixType.cols << "   (declared at line " << info.line << ")" << endl;
            }
        }
        return result.success ? 0 : 1;
    }
    if (!result.success) {
        for (const auto& error : result.errors) {
            cerr << "Semantic error: " << error << endl;
        }
        return 1;
    }
    if (generateCode) {
        CodeGenerator codegen;
        string cppCode = codegen.generate(program);
        ofstream out(outputFile);
        if (!out.is_open()) {
            cerr << "Error: cannot write output file " << outputFile << endl;
            return 1;
        }
        out << cppCode;
        out.close();
        cout << "Generated C++ -> " << outputFile << endl;
    }
    return 0;
}
