#include "minicc/Lexer.hpp"

#include <cctype>

namespace minicc {

Lexer::Lexer(std::string source, std::string fileName)
    : source_(std::move(source)), fileName_(std::move(fileName)) {}

char Lexer::peek(int offset) const {
    size_t pos = index_ + static_cast<size_t>(offset);
    return pos < source_.size() ? source_[pos] : '\0';
}

char Lexer::advance() {
    char c = peek();
    ++index_;
    if (c == '\n') { ++line_; column_ = 1; } else { ++column_; }
    return c;
}

void Lexer::skipWhitespace() {
    while (std::isspace(static_cast<unsigned char>(peek()))) advance();
}

Token Lexer::make(TokenKind kind, std::string text) {
    return Token{kind, std::move(text), Position{fileName_, line_, column_ - 1}};
}

std::vector<Token> Lexer::tokenize(Diagnostics& diagnostics) {
    std::vector<Token> tokens;
    while (peek() != '\0') {
        skipWhitespace();
        if (peek() == '\0') break;
        Position start{fileName_, line_, column_};
        char c = peek();

        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            int startColumn = column_;
            std::string word;
            while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') word.push_back(advance());
            TokenKind kind = TokenKind::Identifier;
            if (word == "let") kind = TokenKind::Let;
            else if (word == "const") kind = TokenKind::Const;
            else if (word == "if") kind = TokenKind::If;
            else if (word == "else") kind = TokenKind::Else;
            else if (word == "while") kind = TokenKind::While;
            else if (word == "fn") kind = TokenKind::Function;
            else if (word == "return") kind = TokenKind::Return;
            else if (word == "print") kind = TokenKind::Print;
            else if (word == "int") kind = TokenKind::IntType;
            else if (word == "float") kind = TokenKind::FloatType;
            else if (word == "bool") kind = TokenKind::BoolType;
            else if (word == "string") kind = TokenKind::StringType;
            else if (word == "void") kind = TokenKind::VoidType;
            else if (word == "true") kind = TokenKind::True;
            else if (word == "false") kind = TokenKind::False;
            tokens.push_back(Token{kind, word, {fileName_, line_, startColumn}});
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(c))) {
            int startColumn = column_;
            std::string number;
            bool hasDot = false;
            while (std::isdigit(static_cast<unsigned char>(peek()))) number.push_back(advance());
            if (peek() == '.') {
                hasDot = true;
                number.push_back(advance());
                if (!std::isdigit(static_cast<unsigned char>(peek()))) {
                    diagnostics.error(start, "malformed floating-point literal");
                }
                while (std::isdigit(static_cast<unsigned char>(peek()))) number.push_back(advance());
            }
            if (std::isalpha(static_cast<unsigned char>(peek())) || peek() == '_') {
                diagnostics.error(start, "invalid character in numeric literal");
                while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') number.push_back(advance());
            }
            tokens.push_back(Token{hasDot ? TokenKind::FloatLiteral : TokenKind::IntLiteral,
                                   number, {fileName_, line_, startColumn}});
            continue;
        }

        if (c == '"') {
            int startColumn = column_;
            advance();
            std::string value;
            bool closed = false;
            while (peek() != '\0') {
                if (peek() == '"') { advance(); closed = true; break; }
                if (peek() == '\\') {
                    advance();
                    char escaped = peek();
                    if (escaped == '\0') break;
                    advance();
                    if (escaped == 'n') value.push_back('\n');
                    else if (escaped == 't') value.push_back('\t');
                    else if (escaped == '"') value.push_back('"');
                    else if (escaped == '\\') value.push_back('\\');
                    else {
                        diagnostics.error(start, "unknown escape sequence");
                        value.push_back(escaped);
                    }
                } else {
                    value.push_back(advance());
                }
            }
            if (!closed) diagnostics.error(start, "unterminated string literal");
            tokens.push_back(Token{TokenKind::StringLiteral, value, {fileName_, line_, startColumn}});
            continue;
        }

        int startColumn = column_;
        advance();
        switch (c) {
            case '(' : tokens.push_back(Token{TokenKind::LeftParen, "(", {fileName_, line_, startColumn}}); break;
            case ')' : tokens.push_back(Token{TokenKind::RightParen, ")", {fileName_, line_, startColumn}}); break;
            case '{' : tokens.push_back(Token{TokenKind::LeftBrace, "{", {fileName_, line_, startColumn}}); break;
            case '}' : tokens.push_back(Token{TokenKind::RightBrace, "}", {fileName_, line_, startColumn}}); break;
            case ';' : tokens.push_back(Token{TokenKind::Semicolon, ";", {fileName_, line_, startColumn}}); break;
            case ':' : tokens.push_back(Token{TokenKind::Colon, ":", {fileName_, line_, startColumn}}); break;
            case ',' : tokens.push_back(Token{TokenKind::Comma, ",", {fileName_, line_, startColumn}}); break;
            case '+' : tokens.push_back(Token{TokenKind::Plus, "+", {fileName_, line_, startColumn}}); break;
            case '-' : tokens.push_back(Token{TokenKind::Minus, "-", {fileName_, line_, startColumn}}); break;
            case '*' : tokens.push_back(Token{TokenKind::Star, "*", {fileName_, line_, startColumn}}); break;
            case '/' : tokens.push_back(Token{TokenKind::Slash, "/", {fileName_, line_, startColumn}}); break;
            case '%' : tokens.push_back(Token{TokenKind::Percent, "%", {fileName_, line_, startColumn}}); break;
            case '=' :
                if (peek() == '=') { advance(); tokens.push_back(Token{TokenKind::EqualEqual, "==", {fileName_, line_, startColumn}}); }
                else tokens.push_back(Token{TokenKind::Equal, "=", {fileName_, line_, startColumn}});
                break;
            case '!':
                if (peek() == '=') { advance(); tokens.push_back(Token{TokenKind::BangEqual, "!=", {fileName_, line_, startColumn}}); }
                else tokens.push_back(Token{TokenKind::Bang, "!", {fileName_, line_, startColumn}});
                break;
            case '<':
                if (peek() == '=') { advance(); tokens.push_back(Token{TokenKind::LessEqual, "<=", {fileName_, line_, startColumn}}); }
                else tokens.push_back(Token{TokenKind::Less, "<", {fileName_, line_, startColumn}});
                break;
            case '>':
                if (peek() == '=') { advance(); tokens.push_back(Token{TokenKind::GreaterEqual, ">=", {fileName_, line_, startColumn}}); }
                else tokens.push_back(Token{TokenKind::Greater, ">", {fileName_, line_, startColumn}});
                break;
            case '&':
                if (peek() == '&') { advance(); tokens.push_back(Token{TokenKind::AndAnd, "&&", {fileName_, line_, startColumn}}); }
                else { diagnostics.error(start, "invalid character '&'; use &&"); tokens.push_back(Token{TokenKind::Invalid, "&", {fileName_, line_, startColumn}}); }
                break;
            case '|':
                if (peek() == '|') { advance(); tokens.push_back(Token{TokenKind::OrOr, "||", {fileName_, line_, startColumn}}); }
                else { diagnostics.error(start, "invalid character '|'; use ||"); tokens.push_back(Token{TokenKind::Invalid, "|", {fileName_, line_, startColumn}}); }
                break;
            default:
                diagnostics.error(start, std::string("invalid character '") + c + "'");
                tokens.push_back(Token{TokenKind::Invalid, std::string(1, c), {fileName_, line_, startColumn}});
        }
    }
    tokens.push_back(Token{TokenKind::End, "", {fileName_, line_, column_}});
    return tokens;
}

} // namespace minicc
