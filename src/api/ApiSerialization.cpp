#include "minicc/api/ApiSerialization.hpp"

#include "minicc/Lexer.hpp"

#include <nlohmann/json.hpp>

#include <utility>

namespace minicc::api {

namespace {

std::string tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::Identifier: return "identifier";
        case TokenKind::IntLiteral: return "integer";
        case TokenKind::FloatLiteral: return "float";
        case TokenKind::StringLiteral: return "string";
        case TokenKind::Let: return "let";
        case TokenKind::Const: return "const";
        case TokenKind::If: return "if";
        case TokenKind::Else: return "else";
        case TokenKind::While: return "while";
        case TokenKind::Function: return "fn";
        case TokenKind::Return: return "return";
        case TokenKind::Print: return "print";
        case TokenKind::IntType: return "int_type";
        case TokenKind::FloatType: return "float_type";
        case TokenKind::BoolType: return "bool_type";
        case TokenKind::StringType: return "string_type";
        case TokenKind::VoidType: return "void_type";
        case TokenKind::True: return "true";
        case TokenKind::False: return "false";
        case TokenKind::LeftParen: return "left_paren";
        case TokenKind::RightParen: return "right_paren";
        case TokenKind::LeftBrace: return "left_brace";
        case TokenKind::RightBrace: return "right_brace";
        case TokenKind::Semicolon: return "semicolon";
        case TokenKind::Colon: return "colon";
        case TokenKind::Comma: return "comma";
        case TokenKind::Plus: return "plus";
        case TokenKind::Minus: return "minus";
        case TokenKind::Star: return "star";
        case TokenKind::Slash: return "slash";
        case TokenKind::Percent: return "percent";
        case TokenKind::Equal: return "equal";
        case TokenKind::EqualEqual: return "equal_equal";
        case TokenKind::Bang: return "bang";
        case TokenKind::BangEqual: return "bang_equal";
        case TokenKind::Less: return "less";
        case TokenKind::LessEqual: return "less_equal";
        case TokenKind::Greater: return "greater";
        case TokenKind::GreaterEqual: return "greater_equal";
        case TokenKind::AndAnd: return "logical_and";
        case TokenKind::OrOr: return "logical_or";
        case TokenKind::End: return "eof";
        case TokenKind::Invalid: return "invalid";
    }
    return "unknown";
}

} // namespace

nlohmann::json serializeError(std::string code, std::string message) {
    return {
        {"success", false},
        {"error", {{"code", std::move(code)}, {"message", std::move(message)}}},
        {"diagnostics", nlohmann::json::array()}
    };
}

nlohmann::json serializeCompilation(const CompilationResult& result) {
    nlohmann::json tokens = nlohmann::json::array();
    for (const auto& token : result.tokens) {
        tokens.push_back({
            {"type", tokenKindName(token.kind)},
            {"lexeme", token.text},
            {"line", token.position.line},
            {"column", token.position.column}
        });
    }

    nlohmann::json diagnostics = nlohmann::json::array();
    for (const auto& diagnostic : result.diagnostics) {
        diagnostics.push_back({
            {"line", diagnostic.position.line},
            {"column", diagnostic.position.column},
            {"message", diagnostic.message}
        });
    }

    return {
        {"success", result.success},
        {"compiler_version", kCompilerVersion},
        {"language_version", kLanguageVersion},
        {"tokens", std::move(tokens)},
        {"ast", result.ast ? nlohmann::json(*result.ast) : nlohmann::json(nullptr)},
        {"semantic", {{"status", result.semanticStatus}}},
        {"ir", result.ir ? nlohmann::json(*result.ir) : nlohmann::json(nullptr)},
        {"generated_c", result.generatedC ? nlohmann::json(*result.generatedC) : nlohmann::json(nullptr)},
        {"diagnostics", std::move(diagnostics)}
    };
}

} // namespace minicc::api
