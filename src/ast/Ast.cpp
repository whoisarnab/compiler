#include "minicc/Ast.hpp"

#include <sstream>

namespace minicc {

static void indent(std::ostringstream& out, int level);
static std::string tokenName(TokenKind kind) {
    switch (kind) {
        case TokenKind::Plus: return "+";
        case TokenKind::Minus: return "-";
        case TokenKind::Star: return "*";
        case TokenKind::Slash: return "/";
        case TokenKind::Percent: return "%";
        case TokenKind::EqualEqual: return "==";
        case TokenKind::BangEqual: return "!=";
        case TokenKind::Less: return "<";
        case TokenKind::LessEqual: return "<=";
        case TokenKind::Greater: return ">";
        case TokenKind::GreaterEqual: return ">=";
        case TokenKind::AndAnd: return "&&";
        case TokenKind::OrOr: return "||";
        case TokenKind::Bang: return "!";
        default: return "?";
    }
}

static std::string exprToString(const Expr& expr, int level) {
    std::ostringstream out;
    indent(out, level);
    if (auto* literal = dynamic_cast<const LiteralExpr*>(&expr)) {
        out << "Literal(" << typeName(literal->type) << ", " << literal->value << ")";
    } else if (auto* variable = dynamic_cast<const VariableExpr*>(&expr)) {
        out << "Variable(" << variable->name << ")";
    } else if (auto* unary = dynamic_cast<const UnaryExpr*>(&expr)) {
        out << "Unary(" << tokenName(unary->op) << ")\n" << exprToString(*unary->operand, level + 1);
    } else if (auto* binary = dynamic_cast<const BinaryExpr*>(&expr)) {
        out << "Binary(" << tokenName(binary->op) << ")\n"
            << exprToString(*binary->left, level + 1) << '\n'
            << exprToString(*binary->right, level + 1);
    } else if (auto* call = dynamic_cast<const CallExpr*>(&expr)) {
        out << "Call(" << call->name << ")";
        for (const auto& argument : call->arguments) {
            out << '\n' << exprToString(*argument, level + 1);
        }
    }
    return out.str();
}

static void indent(std::ostringstream& out, int level) {
    for (int i = 0; i < level; ++i) out << "  ";
}

static std::string stmtToString(const Stmt& stmt, int level);

static std::string stmtToString(const Stmt& stmt, int level) {
    std::ostringstream out;
    indent(out, level);
    if (auto* var = dynamic_cast<const VarDeclStmt*>(&stmt)) {
        out << "VarDecl(" << var->name << ": " << typeName(var->type) << ")";
        if (var->initializer) out << '\n' << exprToString(*var->initializer, level + 1);
    } else if (auto* expr = dynamic_cast<const ExprStmt*>(&stmt)) {
        out << "Expression\n" << exprToString(*expr->expression, level + 1);
    } else if (auto* assign = dynamic_cast<const AssignStmt*>(&stmt)) {
        out << "Assign(" << assign->name << ")\n" << exprToString(*assign->value, level + 1);
    } else if (auto* block = dynamic_cast<const BlockStmt*>(&stmt)) {
        out << "Block";
        for (const auto& child : block->statements) out << '\n' << stmtToString(*child, level + 1);
    } else if (auto* ifStmt = dynamic_cast<const IfStmt*>(&stmt)) {
        out << "If\n" << exprToString(*ifStmt->condition, level + 1)
            << '\n' << stmtToString(*ifStmt->thenBranch, level + 1);
        if (ifStmt->elseBranch) out << '\n' << stmtToString(*ifStmt->elseBranch, level + 1);
    } else if (auto* loop = dynamic_cast<const WhileStmt*>(&stmt)) {
        out << "While\n" << exprToString(*loop->condition, level + 1)
            << '\n' << stmtToString(*loop->body, level + 1);
    } else if (auto* ret = dynamic_cast<const ReturnStmt*>(&stmt)) {
        out << "Return";
        if (ret->value) out << '\n' << exprToString(*ret->value, level + 1);
    } else if (auto* fn = dynamic_cast<const FunctionStmt*>(&stmt)) {
        out << "Function(" << fn->name << "): " << typeName(fn->returnType);
        for (const auto& child : fn->body) out << '\n' << stmtToString(*child, level + 1);
    }
    return out.str();
}

std::string astToString(const Program& program) {
    std::ostringstream out;
    out << "Program";
    for (const auto& statement : program.statements) out << '\n' << stmtToString(*statement, 1);
    return out.str();
}

} // namespace minicc
