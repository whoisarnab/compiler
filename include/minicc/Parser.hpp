#pragma once

#include "minicc/Ast.hpp"
#include "minicc/Common.hpp"

namespace minicc {

class Parser {
public:
    Parser(std::vector<Token> tokens, std::string fileName);
    std::unique_ptr<Program> parse(Diagnostics& diagnostics);

private:
    std::vector<Token> tokens_;
    std::string fileName_;
    size_t current_{0};

    const Token& peek() const;
    const Token& previous() const;
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    const Token& advance();
    bool isAtEnd() const;
    const Token& consume(TokenKind kind, const std::string& message, Diagnostics& diagnostics);

    StmtPtr declaration(Diagnostics&);
    StmtPtr variableDeclaration(Diagnostics&);
    StmtPtr functionDeclaration(Diagnostics&);
    StmtPtr statement(Diagnostics&);
    StmtPtr ifStatement(Diagnostics&);
    StmtPtr whileStatement(Diagnostics&);
    StmtPtr returnStatement(Diagnostics&);
    StmtPtr blockStatement(Diagnostics&);
    StmtPtr expressionStatement(Diagnostics&);
    ExprPtr expression(Diagnostics&);
    ExprPtr logicalOr(Diagnostics&);
    ExprPtr logicalAnd(Diagnostics&);
    ExprPtr equality(Diagnostics&);
    ExprPtr comparison(Diagnostics&);
    ExprPtr term(Diagnostics&);
    ExprPtr factor(Diagnostics&);
    ExprPtr unary(Diagnostics&);
    ExprPtr primary(Diagnostics&);
};

} // namespace minicc
