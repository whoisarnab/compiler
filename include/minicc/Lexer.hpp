#pragma once

#include "minicc/Common.hpp"

#include <string>
#include <vector>

namespace minicc {

enum class TokenKind {
    Identifier, IntLiteral, FloatLiteral, StringLiteral,
    Let, Const, If, Else, While, Function, Return, Print,
    IntType, FloatType, BoolType, StringType, VoidType,
    True, False,
    LeftParen, RightParen, LeftBrace, RightBrace, Semicolon, Colon, Comma,
    Plus, Minus, Star, Slash, Percent,
    Equal, EqualEqual, Bang, BangEqual,
    Less, LessEqual, Greater, GreaterEqual,
    AndAnd, OrOr,
    End, Invalid
};

struct Token {
    TokenKind kind{TokenKind::Invalid};
    std::string text;
    Position position;
};

class Lexer {
public:
    Lexer(std::string source, std::string fileName);
    std::vector<Token> tokenize(Diagnostics& diagnostics);

private:
    std::string source_;
    std::string fileName_;
    size_t index_{0};
    int line_{1};
    int column_{1};

    char peek(int offset = 0) const;
    char advance();
    void skipWhitespace();
    Token make(TokenKind kind, std::string text);
};

} // namespace minicc
