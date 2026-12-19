#include "../include/parser.hpp"
#include <sstream>
#include <stdexcept>
using namespace std;

Parser::Parser(const vector<Token>& tokens) : tokens(tokens), pos(0) {}

// Human-readable token for error messages: "'print'" or "end of input"
static string describe(const Token& t) {
    if (t.type == TokenType::END_OF_FILE) return "end of input";
    return "'" + t.value + "'";
}

Token Parser::current() const {
    if (pos >= tokens.size()) {
        // Past the last token: report the position just after it
        if (tokens.empty()) return Token(TokenType::END_OF_FILE, "", 1, 1);
        const Token& last = tokens.back();
        return Token(TokenType::END_OF_FILE, "", last.line, last.column + last.value.size());
    }
    return tokens[pos];
}

Token Parser::peek(int offset) const {
    long idx = (long)pos + offset;
    if (idx < 0 || idx >= (long)tokens.size()) {
        return Token(TokenType::END_OF_FILE, "", 0, 0);
    }
    return tokens[idx];
}

bool Parser::match(TokenType type) {
    if (current().type == type) {
        pos++;
        return true;
    }
    return false;
}

Token Parser::consume(TokenType type, const string& expected) {
    if (current().type == type) {
        Token token = current();
        pos++;
        return token;
    }
    
    stringstream ss;
    ss << "Expected '" << expected << "' but found " << describe(current())
       << " at line " << current().line << ", column " << current().column;
    throw runtime_error(ss.str());
}

bool Parser::isAtEnd() const {
    return pos >= tokens.size() || current().type == TokenType::END_OF_FILE;
}

unique_ptr<Program> Parser::parse() {
    auto program = make_unique<Program>();
    
    while (!isAtEnd()) {
        if (current().type == TokenType::ERROR) {
            stringstream ss;
            ss << "Lexer error at line " << current().line << ", column " << current().column << ": " << current().value;
            throw runtime_error(ss.str());
        }
        
        auto stmt = parseStatement();
        if (stmt) {
            program->statements.push_back(chotiMove(stmt));
        }
    }
    
    return program;
}

unique_ptr<Statement> Parser::parseStatement() {
    if (match(TokenType::MATRIX)) {
        return parseMatrixDeclaration();
    } else if (match(TokenType::PRINT)) {
        return parsePrint();
    } else if (current().type == TokenType::IDENTIFIER) {
        return parseAssignment();
    }
    
    stringstream ss;
    ss << "A statement must start with 'matrix', 'print' or a variable name, but found "
       << describe(current()) << " at line " << current().line << ", column " << current().column;
    throw runtime_error(ss.str());
}

unique_ptr<Statement> Parser::parseMatrixDeclaration() {
    Token id = consume(TokenType::IDENTIFIER, "identifier");
    consume(TokenType::ASSIGN, "=");
    auto expr = parseExpression();
    consume(TokenType::SEMICOLON, ";");
    
    return make_unique<MatrixDeclaration>(
        id.value, chotiMove(expr), id.line, id.column
    );
}

unique_ptr<Statement> Parser::parseAssignment() {
    Token id = current();
    consume(TokenType::IDENTIFIER, "identifier");
    consume(TokenType::ASSIGN, "=");
    auto expr = parseExpression();
    consume(TokenType::SEMICOLON, ";");
    
    return make_unique<AssignmentStatement>(
        id.value, chotiMove(expr), id.line, id.column
    );
}

unique_ptr<Statement> Parser::parsePrint() {
    int line = current().line;
    int col = current().column;
    consume(TokenType::LPAREN, "(");
    auto expr = parseExpression();
    consume(TokenType::RPAREN, ")");
    consume(TokenType::SEMICOLON, ";");
    
    return make_unique<PrintStatement>(chotiMove(expr), line, col);
}

unique_ptr<Expression> Parser::parseExpression() {
    auto left = parseTerm();
    
    while (match(TokenType::PLUS) || match(TokenType::MINUS)) {
        Token opToken = peek(-1);  // remember the operator before parsing the right side
        auto right = parseTerm();
        left = make_unique<BinaryOp>(opToken.type, chotiMove(left), chotiMove(right),
                                     opToken.line, opToken.column);
    }
    
    return left;
}

unique_ptr<Expression> Parser::parseTerm() {
    auto left = parseFactor();
    
    while (match(TokenType::MULTIPLY) || match(TokenType::DIVIDE)) {
        Token opToken = peek(-1);  // remember the operator before parsing the right side
        auto right = parseFactor();
        left = make_unique<BinaryOp>(opToken.type, chotiMove(left), chotiMove(right),
                                     opToken.line, opToken.column);
    }
    
    return left;
}

unique_ptr<Expression> Parser::parseFactor() {
    if (match(TokenType::NUMBER)) {
        Token token = peek(-1);
        double value;
        try {
            value = stod(token.value);
        } catch (const exception&) {
            stringstream ss;
            ss << "Invalid number '" << token.value << "' at line " << token.line << ", column " << token.column;
            throw runtime_error(ss.str());
        }
        return make_unique<NumberLiteral>(value, token.line, token.column);
    }
    
    if (match(TokenType::IDENTIFIER)) {
        Token token = peek(-1);
        return make_unique<Identifier>(token.value, token.line, token.column);
    }
    
    // Unary minus: -A, -(A + B), 2 * -3
    if (match(TokenType::MINUS)) {
        Token minus = peek(-1);
        auto operand = parseFactor();
        return make_unique<UnaryOp>(TokenType::MINUS, chotiMove(operand), minus.line, minus.column);
    }

    if (match(TokenType::TRANSPOSE)) {
        int line = peek(-1).line;
        int col = peek(-1).column;
        consume(TokenType::LPAREN, "(");
        auto expr = parseExpression();
        consume(TokenType::RPAREN, ")");
        return make_unique<UnaryOp>(TokenType::TRANSPOSE, chotiMove(expr), line, col);
    }
    
    if (match(TokenType::LBRACKET)) {
        return parseMatrixLiteral();
    }
    
    if (match(TokenType::LPAREN)) {
        auto expr = parseExpression();
        consume(TokenType::RPAREN, ")");
        return expr;
    }
    
    stringstream ss;
    ss << "Expected a number, variable, matrix, transpose(...) or '(' but found "
       << describe(current()) << " at line " << current().line << ", column " << current().column;
    throw runtime_error(ss.str());
}

// matrixLiteral -> '[' row (',' row)* ']'      (the outer '[' is already consumed)
unique_ptr<MatrixLiteral> Parser::parseMatrixLiteral() {
    int line = peek(-1).line;
    int col = peek(-1).column;

    vector<vector<double>> rows;
    rows.push_back(parseRow());
    while (match(TokenType::COMMA)) {
        rows.push_back(parseRow());
    }
    consume(TokenType::RBRACKET, "]");

    size_t numRows = rows.size();
    size_t numCols = rows[0].size();
    for (size_t i = 1; i < rows.size(); ++i) {
        if (rows[i].size() != numCols) {
            stringstream ss;
            ss << "Line " << line << ": matrix rows must have the same length (row 1 has "
               << numCols << " values, row " << (i + 1) << " has " << rows[i].size() << ")";
            throw runtime_error(ss.str());
        }
    }

    auto matrix = make_unique<MatrixLiteral>((int)numRows, (int)numCols, line, col);
    matrix->values = rows;
    return matrix;
}

// row -> '[' number (',' number)* ']'
vector<double> Parser::parseRow() {
    consume(TokenType::LBRACKET, "[");
    vector<double> row;
    row.push_back(parseSignedNumber());
    while (match(TokenType::COMMA)) {
        row.push_back(parseSignedNumber());
    }
    consume(TokenType::RBRACKET, "]");
    return row;
}

// number -> '-'? NUMBER      (allows [[-1, 2.5]])
double Parser::parseSignedNumber() {
    bool negative = match(TokenType::MINUS);
    Token num = consume(TokenType::NUMBER, "number");
    double value;
    try {
        value = stod(num.value);
    } catch (const exception&) {
        stringstream ss;
        ss << "Invalid number '" << num.value << "' at line " << num.line << ", column " << num.column;
        throw runtime_error(ss.str());
    }
    return negative ? -value : value;
}
