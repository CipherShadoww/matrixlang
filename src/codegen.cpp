#include "../include/codegen.hpp"
#include <iomanip>
#include <sstream>
#include <limits>
#include <unordered_set>
using namespace std;

string CodeGenerator::generate(unique_ptr<Program>& program) {
    output.str("");
    output.clear();
    indentLevel = 0;
    
    emitLine("#include <vector>");
    emitLine("#include <iostream>");
    emitLine("#include <iomanip>");
    emitLine("");
    emitLine("using namespace std;");
    emitLine("using Matrix = vector<vector<double>>;");
    emitLine("");
    
    emitLine("Matrix add(const Matrix& a, const Matrix& b) {");
    increaseIndent();
    emitLine("Matrix result(a.size(), vector<double>(a[0].size()));");
    emitLine("for (size_t i = 0; i < a.size(); ++i) {");
    increaseIndent();
    emitLine("for (size_t j = 0; j < a[0].size(); ++j) {");
    increaseIndent();
    emitLine("result[i][j] = a[i][j] + b[i][j];");
    decreaseIndent();
    emitLine("}");
    decreaseIndent();
    emitLine("}");
    emitLine("return result;");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    
    emitLine("Matrix sub(const Matrix& a, const Matrix& b) {");
    increaseIndent();
    emitLine("Matrix result(a.size(), vector<double>(a[0].size()));");
    emitLine("for (size_t i = 0; i < a.size(); ++i) {");
    increaseIndent();
    emitLine("for (size_t j = 0; j < a[0].size(); ++j) {");
    increaseIndent();
    emitLine("result[i][j] = a[i][j] - b[i][j];");
    decreaseIndent();
    emitLine("}");
    decreaseIndent();
    emitLine("}");
    emitLine("return result;");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    
    emitLine("Matrix mul(const Matrix& a, const Matrix& b) {");
    increaseIndent();
    emitLine("Matrix result(a.size(), vector<double>(b[0].size(), 0.0));");
    emitLine("for (size_t i = 0; i < a.size(); ++i) {");
    increaseIndent();
    emitLine("for (size_t j = 0; j < b[0].size(); ++j) {");
    increaseIndent();
    emitLine("for (size_t k = 0; k < a[0].size(); ++k) {");
    increaseIndent();
    emitLine("result[i][j] += a[i][k] * b[k][j];");
    decreaseIndent();
    emitLine("}");
    decreaseIndent();
    emitLine("}");
    decreaseIndent();
    emitLine("}");
    emitLine("return result;");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    
    emitLine("Matrix scale(const Matrix& a, double s) {");
    increaseIndent();
    emitLine("Matrix result(a.size(), vector<double>(a[0].size()));");
    emitLine("for (size_t i = 0; i < a.size(); ++i) {");
    increaseIndent();
    emitLine("for (size_t j = 0; j < a[0].size(); ++j) {");
    increaseIndent();
    emitLine("result[i][j] = a[i][j] * s;");
    decreaseIndent();
    emitLine("}");
    decreaseIndent();
    emitLine("}");
    emitLine("return result;");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    
    emitLine("Matrix scale(double s, const Matrix& a) {");
    increaseIndent();
    emitLine("return scale(a, s);");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    
    emitLine("Matrix divide(const Matrix& a, double s) {");
    increaseIndent();
    emitLine("Matrix result(a.size(), vector<double>(a[0].size()));");
    emitLine("for (size_t i = 0; i < a.size(); ++i) {");
    increaseIndent();
    emitLine("for (size_t j = 0; j < a[0].size(); ++j) {");
    increaseIndent();
    emitLine("result[i][j] = a[i][j] / s;");
    decreaseIndent();
    emitLine("}");
    decreaseIndent();
    emitLine("}");
    emitLine("return result;");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    
    emitLine("Matrix transpose(const Matrix& a) {");
    increaseIndent();
    emitLine("Matrix result(a[0].size(), vector<double>(a.size()));");
    emitLine("for (size_t i = 0; i < a.size(); ++i) {");
    increaseIndent();
    emitLine("for (size_t j = 0; j < a[0].size(); ++j) {");
    increaseIndent();
    emitLine("result[j][i] = a[i][j];");
    decreaseIndent();
    emitLine("}");
    decreaseIndent();
    emitLine("}");
    emitLine("return result;");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    
    emitLine("void printMatrix(const Matrix& m) {");
    increaseIndent();
    emitLine("for (size_t i = 0; i < m.size(); ++i) {");
    increaseIndent();
    emitLine("for (size_t j = 0; j < m[0].size(); ++j) {");
    increaseIndent();
    emitLine("if (j > 0) cout << \" \";");
    emitLine("cout << m[i][j];");
    decreaseIndent();
    emitLine("}");
    emitLine("cout << endl;");
    decreaseIndent();
    emitLine("}");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    emitLine("void printMatrix(double d) {");
    increaseIndent();
    emitLine("cout << d << endl;");
    decreaseIndent();
    emitLine("}");
    emitLine("");
    
    emitLine("Matrix operator+(const Matrix& a, const Matrix& b) { return add(a, b); }");
    emitLine("Matrix operator+(const Matrix& a, double b) {");
    increaseIndent();
    emitLine("Matrix scalarMat(a.size(), vector<double>(a[0].size(), b));");
    emitLine("return add(a, scalarMat);");
    decreaseIndent();
    emitLine("}");
    emitLine("Matrix operator+(double a, const Matrix& b) {");
    increaseIndent();
    emitLine("Matrix scalarMat(b.size(), vector<double>(b[0].size(), a));");
    emitLine("return add(scalarMat, b);");
    decreaseIndent();
    emitLine("}");
    emitLine("Matrix operator-(const Matrix& a, const Matrix& b) { return sub(a, b); }");
    emitLine("Matrix operator-(const Matrix& a, double b) {");
    increaseIndent();
    emitLine("Matrix scalarMat(a.size(), vector<double>(a[0].size(), b));");
    emitLine("return sub(a, scalarMat);");
    decreaseIndent();
    emitLine("}");
    emitLine("Matrix operator-(double a, const Matrix& b) {");
    increaseIndent();
    emitLine("Matrix scalarMat(b.size(), vector<double>(b[0].size(), a));");
    emitLine("return sub(scalarMat, b);");
    decreaseIndent();
    emitLine("}");
    emitLine("Matrix operator*(const Matrix& a, const Matrix& b) { return mul(a, b); }");
    emitLine("Matrix operator*(const Matrix& a, double b) { return scale(a, b); }");
    emitLine("Matrix operator*(double a, const Matrix& b) { return scale(b, a); }");
    emitLine("Matrix operator/(const Matrix& a, double b) { return divide(a, b); }");
    emitLine("Matrix operator-(const Matrix& a) { return scale(a, -1.0); }");
    emitLine("Matrix toMatrix(double d) { return Matrix{{d}}; }  // a scalar stored in a matrix variable is 1x1");
    emitLine("");
    
    emitLine("int main() {");
    increaseIndent();
    
    generateProgram(program.get());
    
    emitLine("return 0;");
    decreaseIndent();
    emitLine("}");
    
    return output.str();
}

void CodeGenerator::emit(const string& code) {
    output << code;
}

void CodeGenerator::emitLine(const string& code) {
    output << getIndent() << code << "\n";
}

void CodeGenerator::increaseIndent() {
    indentLevel++;
}

void CodeGenerator::decreaseIndent() {
    if (indentLevel > 0) indentLevel--;
}

string CodeGenerator::getIndent() {
    return string(indentLevel * 2, ' ');
}

void CodeGenerator::generateProgram(Program* program) {
    for (auto& stmt : program->statements) {
        generateStatement(stmt.get());
    }
}

void CodeGenerator::generateStatement(Statement* stmt) {
    if (auto* decl = dynamic_cast<MatrixDeclaration*>(stmt)) {
        generateMatrixDeclaration(decl);
    } else if (auto* assign = dynamic_cast<AssignmentStatement*>(stmt)) {
        generateAssignment(assign);
    } else if (auto* print = dynamic_cast<PrintStatement*>(stmt)) {
        generatePrint(print);
    }
}

void CodeGenerator::generateMatrixDeclaration(MatrixDeclaration* decl) {
    // matrix A = <expr>;   ->   Matrix A = <expr>;
    emit(getIndent() + "Matrix " + sanitizeIdentifier(decl->name) + " = ");
    generateValue(decl->value.get(), decl->valueIsScalar);
    emit(";\n");
}

void CodeGenerator::generateAssignment(AssignmentStatement* assign) {
    // A = <expr>;   ->   A = <expr>;
    emit(getIndent() + sanitizeIdentifier(assign->name) + " = ");
    generateValue(assign->value.get(), assign->valueIsScalar);
    emit(";\n");
}

// Semantic analysis marks scalar values stored in matrix variables; wrap them as 1x1 matrices
void CodeGenerator::generateValue(Expression* expr, bool isScalar) {
    if (isScalar) emit("toMatrix(");
    generateExpression(expr);
    if (isScalar) emit(")");
}

void CodeGenerator::generatePrint(PrintStatement* print) {
    emit(getIndent() + "printMatrix(");
    generateExpression(print->expr.get());
    emit(");\n");
}

void CodeGenerator::generateExpression(Expression* expr) {
    if (auto* num = dynamic_cast<NumberLiteral*>(expr)) {
        output << formatNumber(num->value);
    } else if (auto* id = dynamic_cast<Identifier*>(expr)) {
        output << sanitizeIdentifier(id->name);
    } else if (auto* matrix = dynamic_cast<MatrixLiteral*>(expr)) {
        generateMatrixLiteral(matrix);
    } else if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        generateBinaryOp(binOp);
    } else if (auto* unOp = dynamic_cast<UnaryOp*>(expr)) {
        generateUnaryOp(unOp);
    }
}

void CodeGenerator::generateMatrixLiteral(MatrixLiteral* matrix) {
    // [[1,2],[3,4]]   ->   Matrix{{1.0, 2.0}, {3.0, 4.0}}
    output << "Matrix{";
    for (size_t i = 0; i < matrix->values.size(); ++i) {
        output << "{";
        for (size_t j = 0; j < matrix->values[i].size(); ++j) {
            output << formatNumber(matrix->values[i][j]);
            if (j + 1 < matrix->values[i].size()) output << ", ";
        }
        output << "}";
        if (i + 1 < matrix->values.size()) output << ", ";
    }
    output << "}";
}

// Shortest text that reads back as exactly the same double, always a C++ double literal
// (1 -> "1.0", 0.1 -> "0.1", 1e-11 -> "1e-11"); negatives are parenthesised
string CodeGenerator::formatNumber(double value) {
    string text;
    for (int precision = 15; precision <= numeric_limits<double>::max_digits10; ++precision) {
        stringstream ss;
        ss << setprecision(precision) << value;
        text = ss.str();
        if (stod(text) == value) break;
    }
    if (text.find_first_of(".e") == string::npos) text += ".0";
    if (value < 0) text = "(" + text + ")";
    return text;
}

void CodeGenerator::generateBinaryOp(BinaryOp* op) {

    if (op->op == TokenType::PLUS) {

        emit("(");
        generateExpression(op->left.get());
        emit(" + ");
        generateExpression(op->right.get());
        emit(")");
    } else if (op->op == TokenType::MINUS) {

        emit("(");
        generateExpression(op->left.get());
        emit(" - ");
        generateExpression(op->right.get());
        emit(")");
    } else if (op->op == TokenType::MULTIPLY) {

        emit("(");
        generateExpression(op->left.get());
        emit(" * ");
        generateExpression(op->right.get());
        emit(")");
    } else if (op->op == TokenType::DIVIDE) {

        emit("(");
        generateExpression(op->left.get());
        emit(" / ");
        generateExpression(op->right.get());
        emit(")");
    }
}

void CodeGenerator::generateUnaryOp(UnaryOp* op) {
    if (op->op == TokenType::MINUS) {
        emit("(-");
        generateExpression(op->operand.get());
        emit(")");
    } else if (op->op == TokenType::TRANSPOSE) {
        emit("transpose(");
        generateExpression(op->operand.get());
        emit(")");
    }
}

string CodeGenerator::sanitizeIdentifier(const string& name) {
    // Names that would clash with C++ keywords or with the generated helpers get a trailing '_'
    static const unordered_set<string> reserved = {
        // C++ keywords
        "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break",
        "case", "catch", "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept",
        "const", "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await",
        "co_return", "co_yield", "decltype", "default", "delete", "do", "double", "dynamic_cast",
        "else", "enum", "explicit", "export", "extern", "false", "float", "for", "friend", "goto",
        "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept", "not", "not_eq",
        "nullptr", "operator", "or", "or_eq", "private", "protected", "public", "register",
        "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static",
        "static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local",
        "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
        "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq",
        // names used by the generated program
        "main", "std", "Matrix", "vector", "cout", "endl", "add", "sub", "mul", "scale", "divide",
        "transpose", "printMatrix", "toMatrix"
    };

    string result = name;
    for (char& c : result) {
        if (!isalnum(static_cast<unsigned char>(c)) && c != '_') c = '_';
    }
    if (result.empty() || !isalpha(static_cast<unsigned char>(result[0]))) {
        result = "v" + result;  // leading '_' names are reserved in C++
    }
    if (reserved.count(result)) {
        result += "_";
    }
    return result;
}
