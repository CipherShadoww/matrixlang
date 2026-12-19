#ifndef AST_HPP
#define AST_HPP

#include <string>
#include <vector>
#include <memory>
#include <variant>
#include <type_traits>
#include "../include/lexer.hpp"
using namespace std;

template <typename T>
typename remove_reference<T>::type&& chotiMove(T&& x) {
    using Pure = typename remove_reference<T>::type;
    return static_cast<Pure&&>(x);
}

struct ASTNode;
struct Program;
struct Statement;
struct Expression;
struct MatrixLiteral;
struct BinaryOp;
struct UnaryOp;
struct Identifier;
struct NumberLiteral;
struct PrintStatement;
struct AssignmentStatement;
struct MatrixDeclaration;

struct ASTNode {
    virtual ~ASTNode() = default;
};

struct Program : ASTNode {
    vector<unique_ptr<Statement>> statements;
};

struct Statement : ASTNode {};

struct MatrixDeclaration : Statement {
    string name;
    unique_ptr<Expression> value;
    int line;
    int column;
    bool valueIsScalar = false;  // set by semantic analysis; codegen wraps a scalar as a 1x1 matrix
    
    MatrixDeclaration(const string& n, unique_ptr<Expression> v, int l, int c)
        : name(n), value(chotiMove(v)), line(l), column(c) {}
};

struct AssignmentStatement : Statement {
    string name;
    unique_ptr<Expression> value;
    int line;
    int column;
    bool valueIsScalar = false;  // set by semantic analysis; codegen wraps a scalar as a 1x1 matrix
    
    AssignmentStatement(const string& n, unique_ptr<Expression> v, int l, int c)
        : name(n), value(chotiMove(v)), line(l), column(c) {}
};

struct PrintStatement : Statement {
    unique_ptr<Expression> expr;
    int line;
    int column;
    
    PrintStatement(unique_ptr<Expression> e, int l, int c)
        : expr(chotiMove(e)), line(l), column(c) {}
};

struct Expression : ASTNode {};

struct MatrixLiteral : Expression {
    vector<vector<double>> values;
    int rows;
    int cols;
    int line;
    int column;
    
    MatrixLiteral(int r, int c, int l, int col)
        : rows(r), cols(c), line(l), column(col) {
        values.resize(r, vector<double>(c, 0.0));
    }
};

struct NumberLiteral : Expression {
    double value;
    int line;
    int column;
    
    NumberLiteral(double v, int l, int c) : value(v), line(l), column(c) {}
};

struct Identifier : Expression {
    string name;
    int line;
    int column;
    
    Identifier(const string& n, int l, int c) : name(n), line(l), column(c) {}
};

struct BinaryOp : Expression {
    TokenType op;
    unique_ptr<Expression> left;
    unique_ptr<Expression> right;
    int line;
    int column;
    
    BinaryOp(TokenType o, unique_ptr<Expression> l, unique_ptr<Expression> r, int ln, int col)
        : op(o), left(chotiMove(l)), right(chotiMove(r)), line(ln), column(col) {}
};

struct UnaryOp : Expression {
    TokenType op;  // TRANSPOSE or MINUS (negation)
    unique_ptr<Expression> operand;
    int line;
    int column;
    
    UnaryOp(TokenType o, unique_ptr<Expression> opd, int ln, int col)
        : op(o), operand(chotiMove(opd)), line(ln), column(col) {}
};

#endif
