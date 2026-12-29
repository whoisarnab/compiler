#include "minicc/Parser.hpp"

#include <stdexcept>

namespace minicc {

namespace {
class ParseFailure final : public std::exception {};
} // namespace

Parser::Parser(std::vector<Token> tokens, std::string fileName)
    : tokens_(std::move(tokens)), fileName_(std::move(fileName)) {}

const Token& Parser::peek() const { return tokens_[current_]; }
const Token& Parser::previous() const { return tokens_[current_ - 1]; }
bool Parser::check(TokenKind kind) const { return peek().kind == kind; }
bool Parser::isAtEnd() const { return peek().kind == TokenKind::End; }
bool Parser::match(TokenKind kind) {
    if (!check(kind)) return false;
    advance();
    return true;
}
const Token& Parser::advance() {
    if (!isAtEnd()) ++current_;
    return previous();
}
const Token& Parser::consume(TokenKind kind, const std::string& message, Diagnostics& diagnostics) {
    if (check(kind)) return advance();
    diagnostics.error(peek().position, message);
    throw ParseFailure{};
}

std::unique_ptr<Program> Parser::parse(Diagnostics& diagnostics) {
    auto program = std::make_unique<Program>();
    try {
        while (!isAtEnd()) {
            if (StmtPtr stmt = declaration(diagnostics)) program->statements.push_back(std::move(stmt));
        }
    } catch (const ParseFailure&) {
    }
    return program;
}

StmtPtr Parser::declaration(Diagnostics& diagnostics) {
    if (match(TokenKind::Let) || match(TokenKind::Const)) {
        bool isConst = previous().kind == TokenKind::Const;
        const Token& name = consume(TokenKind::Identifier, "expected variable name", diagnostics);
        consume(TokenKind::Colon, "expected ':' after variable name", diagnostics);
        ValueType type = ValueType::Int;
        if (match(TokenKind::IntType)) type = ValueType::Int;
        else if (match(TokenKind::FloatType)) type = ValueType::Float;
        else if (match(TokenKind::BoolType)) type = ValueType::Bool;
        else if (match(TokenKind::StringType)) type = ValueType::String;
        else diagnostics.error(peek().position, "expected a type name");
        consume(TokenKind::Equal, "expected '=' in variable declaration", diagnostics);
        ExprPtr initializer = expression(diagnostics);
        consume(TokenKind::Semicolon, "missing ';' after variable declaration", diagnostics);
        auto stmt = std::make_unique<VarDeclStmt>();
        stmt->position = name.position; stmt->isConst = isConst;
        stmt->name = name.text; stmt->type = type; stmt->initializer = std::move(initializer);
        return stmt;
    }
    if (match(TokenKind::Function)) return functionDeclaration(diagnostics);
    return statement(diagnostics);
}

StmtPtr Parser::functionDeclaration(Diagnostics& diagnostics) {
    const Token& name = consume(TokenKind::Identifier, "expected function name", diagnostics);
    consume(TokenKind::LeftParen, "expected '(' after function name", diagnostics);
    std::vector<Parameter> parameters;
    if (!check(TokenKind::RightParen)) {
        do {
            const Token& parameter = consume(TokenKind::Identifier, "expected parameter name", diagnostics);
            consume(TokenKind::Colon, "expected ':' after parameter name", diagnostics);
            ValueType type = ValueType::Int;
            if (match(TokenKind::IntType)) type = ValueType::Int;
            else if (match(TokenKind::FloatType)) type = ValueType::Float;
            else if (match(TokenKind::BoolType)) type = ValueType::Bool;
            else if (match(TokenKind::StringType)) type = ValueType::String;
            else diagnostics.error(peek().position, "expected parameter type");
            parameters.push_back(Parameter{parameter.text, type, parameter.position});
        } while (match(TokenKind::Comma));
    }
    consume(TokenKind::RightParen, "expected ')' after parameters", diagnostics);
    consume(TokenKind::Colon, "expected ':' before return type", diagnostics);
    ValueType returnType = ValueType::Void;
    if (match(TokenKind::IntType)) returnType = ValueType::Int;
    else if (match(TokenKind::FloatType)) returnType = ValueType::Float;
    else if (match(TokenKind::BoolType)) returnType = ValueType::Bool;
    else if (match(TokenKind::StringType)) returnType = ValueType::String;
    else if (match(TokenKind::VoidType)) returnType = ValueType::Void;
    else diagnostics.error(peek().position, "expected function return type");
    consume(TokenKind::LeftBrace, "expected '{' before function body", diagnostics);

    auto fn = std::make_unique<FunctionStmt>();
    fn->position = name.position;
    fn->name = name.text;
    fn->parameters = std::move(parameters);
    fn->returnType = returnType;
    while (!check(TokenKind::RightBrace) && !isAtEnd()) {
        if (StmtPtr stmt = declaration(diagnostics)) fn->body.push_back(std::move(stmt));
    }
    consume(TokenKind::RightBrace, "expected '}' after function body", diagnostics);
    return fn;
}

StmtPtr Parser::statement(Diagnostics& diagnostics) {
    if (match(TokenKind::If)) return ifStatement(diagnostics);
    if (match(TokenKind::While)) return whileStatement(diagnostics);
    if (match(TokenKind::Return)) return returnStatement(diagnostics);
    if (match(TokenKind::LeftBrace)) return blockStatement(diagnostics);
    return expressionStatement(diagnostics);
}

StmtPtr Parser::ifStatement(Diagnostics& diagnostics) {
    consume(TokenKind::LeftParen, "expected '(' after 'if'", diagnostics);
    ExprPtr condition = expression(diagnostics);
    consume(TokenKind::RightParen, "expected ')' after if condition", diagnostics);
    StmtPtr thenBranch = statement(diagnostics);
    StmtPtr elseBranch;
    if (match(TokenKind::Else)) elseBranch = statement(diagnostics);
    auto stmt = std::make_unique<IfStmt>();
    stmt->position = previous().position;
    stmt->condition = std::move(condition);
    stmt->thenBranch = std::move(thenBranch);
    stmt->elseBranch = std::move(elseBranch);
    return stmt;
}

StmtPtr Parser::whileStatement(Diagnostics& diagnostics) {
    consume(TokenKind::LeftParen, "expected '(' after 'while'", diagnostics);
    ExprPtr condition = expression(diagnostics);
    consume(TokenKind::RightParen, "expected ')' after while condition", diagnostics);
    StmtPtr body = statement(diagnostics);
    auto stmt = std::make_unique<WhileStmt>();
    stmt->position = previous().position;
    stmt->condition = std::move(condition);
    stmt->body = std::move(body);
    return stmt;
}

StmtPtr Parser::returnStatement(Diagnostics& diagnostics) {
    Position position = previous().position;
    ExprPtr value;
    if (!check(TokenKind::Semicolon)) value = expression(diagnostics);
    consume(TokenKind::Semicolon, "missing ';' after return", diagnostics);
    auto stmt = std::make_unique<ReturnStmt>();
    stmt->position = position;
    stmt->value = std::move(value);
    return stmt;
}

StmtPtr Parser::blockStatement(Diagnostics& diagnostics) {
    auto block = std::make_unique<BlockStmt>();
    block->position = previous().position;
    while (!check(TokenKind::RightBrace) && !isAtEnd()) {
        if (StmtPtr stmt = declaration(diagnostics)) block->statements.push_back(std::move(stmt));
    }
    consume(TokenKind::RightBrace, "expected '}' after block", diagnostics);
    return block;
}

StmtPtr Parser::expressionStatement(Diagnostics& diagnostics) {
    ExprPtr expr = expression(diagnostics);
    if (match(TokenKind::Semicolon)) {
        auto stmt = std::make_unique<ExprStmt>();
        stmt->position = expr->position;
        stmt->expression = std::move(expr);
        return stmt;
    }
    if (expr) {
        if (auto* variable = dynamic_cast<VariableExpr*>(expr.get()); variable && match(TokenKind::Equal)) {
            ExprPtr value = expression(diagnostics);
            consume(TokenKind::Semicolon, "missing ';' after assignment", diagnostics);
            auto assign = std::make_unique<AssignStmt>();
            assign->position = expr->position;
            assign->name = variable->name;
            assign->value = std::move(value);
            return assign;
        }
    }
    consume(TokenKind::Semicolon, "missing ';' after expression", diagnostics);
    auto stmt = std::make_unique<ExprStmt>();
    stmt->position = expr ? expr->position : previous().position;
    stmt->expression = std::move(expr);
    return stmt;
}

ExprPtr Parser::expression(Diagnostics& diagnostics) { return logicalOr(diagnostics); }

ExprPtr Parser::logicalOr(Diagnostics& diagnostics) {
    ExprPtr expr = logicalAnd(diagnostics);
    while (match(TokenKind::OrOr)) {
        TokenKind op = previous().kind;
        ExprPtr right = logicalAnd(diagnostics);
        auto binary = std::make_unique<BinaryExpr>();
        binary->position = expr->position; binary->left = std::move(expr); binary->op = op; binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

ExprPtr Parser::logicalAnd(Diagnostics& diagnostics) {
    ExprPtr expr = equality(diagnostics);
    while (match(TokenKind::AndAnd)) {
        TokenKind op = previous().kind;
        ExprPtr right = equality(diagnostics);
        auto binary = std::make_unique<BinaryExpr>();
        binary->position = expr->position; binary->left = std::move(expr); binary->op = op; binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

ExprPtr Parser::equality(Diagnostics& diagnostics) {
    ExprPtr expr = comparison(diagnostics);
    while (match(TokenKind::EqualEqual) || match(TokenKind::BangEqual)) {
        TokenKind op = previous().kind;
        ExprPtr right = comparison(diagnostics);
        auto binary = std::make_unique<BinaryExpr>();
        binary->position = expr->position; binary->left = std::move(expr); binary->op = op; binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

ExprPtr Parser::comparison(Diagnostics& diagnostics) {
    ExprPtr expr = term(diagnostics);
    while (match(TokenKind::Less) || match(TokenKind::LessEqual) ||
           match(TokenKind::Greater) || match(TokenKind::GreaterEqual)) {
        TokenKind op = previous().kind;
        ExprPtr right = term(diagnostics);
        auto binary = std::make_unique<BinaryExpr>();
        binary->position = expr->position; binary->left = std::move(expr); binary->op = op; binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

ExprPtr Parser::term(Diagnostics& diagnostics) {
    ExprPtr expr = factor(diagnostics);
    while (match(TokenKind::Plus) || match(TokenKind::Minus)) {
        TokenKind op = previous().kind;
        ExprPtr right = factor(diagnostics);
        auto binary = std::make_unique<BinaryExpr>();
        binary->position = expr->position; binary->left = std::move(expr); binary->op = op; binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

ExprPtr Parser::factor(Diagnostics& diagnostics) {
    ExprPtr expr = unary(diagnostics);
    while (match(TokenKind::Star) || match(TokenKind::Slash) || match(TokenKind::Percent)) {
        TokenKind op = previous().kind;
        ExprPtr right = unary(diagnostics);
        auto binary = std::make_unique<BinaryExpr>();
        binary->position = expr->position; binary->left = std::move(expr); binary->op = op; binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

ExprPtr Parser::unary(Diagnostics& diagnostics) {
    if (match(TokenKind::Bang) || match(TokenKind::Minus)) {
        TokenKind op = previous().kind;
        ExprPtr operand = unary(diagnostics);
        auto expr = std::make_unique<UnaryExpr>();
        expr->position = previous().position;
        expr->op = op; expr->operand = std::move(operand);
        return expr;
    }
    return primary(diagnostics);
}

ExprPtr Parser::primary(Diagnostics& diagnostics) {
    if (match(TokenKind::IntLiteral) || match(TokenKind::FloatLiteral) ||
        match(TokenKind::StringLiteral) || match(TokenKind::True) || match(TokenKind::False)) {
        const Token& token = previous();
        auto expr = std::make_unique<LiteralExpr>();
        expr->position = token.position;
        expr->value = token.text;
        if (token.kind == TokenKind::IntLiteral) expr->type = ValueType::Int;
        else if (token.kind == TokenKind::FloatLiteral) expr->type = ValueType::Float;
        else if (token.kind == TokenKind::StringLiteral) expr->type = ValueType::String;
        else expr->type = ValueType::Bool;
        return expr;
    }
    if (match(TokenKind::Print)) {
        const Token& token = previous();
        consume(TokenKind::LeftParen, "expected '(' after print", diagnostics);
        auto call = std::make_unique<CallExpr>();
        call->position = token.position;
        call->name = "print";
        if (!check(TokenKind::RightParen)) {
            do { call->arguments.push_back(expression(diagnostics)); } while (match(TokenKind::Comma));
        }
        consume(TokenKind::RightParen, "expected ')' after arguments", diagnostics);
        return call;
    }
    if (match(TokenKind::Identifier)) {
        const Token& token = previous();
        if (match(TokenKind::LeftParen)) {
            auto call = std::make_unique<CallExpr>();
            call->position = token.position;
            call->name = token.text;
            if (!check(TokenKind::RightParen)) {
                do { call->arguments.push_back(expression(diagnostics)); } while (match(TokenKind::Comma));
            }
            consume(TokenKind::RightParen, "expected ')' after arguments", diagnostics);
            return call;
        }
        auto expr = std::make_unique<VariableExpr>();
        expr->position = token.position;
        expr->name = token.text;
        return expr;
    }
    if (match(TokenKind::LeftParen)) {
        ExprPtr expr = expression(diagnostics);
        consume(TokenKind::RightParen, "expected ')' after expression", diagnostics);
        return expr;
    }
    diagnostics.error(peek().position, "unexpected token '" + peek().text + "'; expected expression");
    throw ParseFailure{};
}

} // namespace minicc
