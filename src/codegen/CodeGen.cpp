#include "minicc/CodeGen.hpp"

#include <sstream>
#include <unordered_map>

namespace minicc {

namespace {
class Generator {
public:
    std::string generate(const Program& program) {
        collect(program);
        out_ << "#include <stdio.h>\n";
        out_ << "#include <stdbool.h>\n";
        out_ << "#include <string.h>\n\n";
        for (const auto& stmt : program.statements) {
            if (dynamic_cast<const FunctionStmt*>(stmt.get())) generateStmt(*stmt, 0);
        }
        out_ << "\nint main(void) {\n";
        for (const auto& stmt : program.statements) {
            if (!dynamic_cast<const FunctionStmt*>(stmt.get())) generateStmt(*stmt, 1);
        }
        out_ << "    return 0;\n}\n";
        return out_.str();
    }

private:
    std::ostringstream out_;
    std::unordered_map<std::string, ValueType> types_;
    std::unordered_map<std::string, ValueType> functionTypes_;

    void collect(const Program& program) {
        for (const auto& stmt : program.statements) collectStmt(*stmt);
    }
    void collectStmt(const Stmt& stmt) {
        if (auto* var = dynamic_cast<const VarDeclStmt*>(&stmt)) types_[var->name] = var->type;
        else if (auto* block = dynamic_cast<const BlockStmt*>(&stmt)) {
            for (const auto& child : block->statements) collectStmt(*child);
        } else if (auto* ifStmt = dynamic_cast<const IfStmt*>(&stmt)) {
            collectStmt(*ifStmt->thenBranch);
            if (ifStmt->elseBranch) collectStmt(*ifStmt->elseBranch);
        } else if (auto* loop = dynamic_cast<const WhileStmt*>(&stmt)) collectStmt(*loop->body);
        else if (auto* fn = dynamic_cast<const FunctionStmt*>(&stmt)) {
            functionTypes_[fn->name] = fn->returnType;
            for (const auto& parameter : fn->parameters) types_[parameter.name] = parameter.type;
            for (const auto& child : fn->body) collectStmt(*child);
        }
    }

    static std::string cType(ValueType type) {
        switch (type) {
            case ValueType::Int: return "long long";
            case ValueType::Float: return "double";
            case ValueType::Bool: return "bool";
            case ValueType::String: return "const char*";
            case ValueType::Void: return "void";
        }
        return "void";
    }

    static void indent(std::ostringstream& out, int level) {
        for (int i = 0; i < level; ++i) out << "    ";
    }

    static std::string escapeString(const std::string& value) {
        std::ostringstream escaped;
        escaped << '"';
        for (char c : value) {
            switch (c) {
                case '\n': escaped << "\\n"; break;
                case '\t': escaped << "\\t"; break;
                case '"': escaped << "\\\""; break;
                case '\\': escaped << "\\\\"; break;
                default: escaped << c; break;
            }
        }
        escaped << '"';
        return escaped.str();
    }

    std::string expr(const Expr& expression) {
        if (auto* literal = dynamic_cast<const LiteralExpr*>(&expression)) {
            if (literal->type == ValueType::String) return escapeString(literal->value);
            if (literal->type == ValueType::Bool) return literal->value == "true" ? "true" : "false";
            return literal->value;
        }
        if (auto* variable = dynamic_cast<const VariableExpr*>(&expression)) return variable->name;
        if (auto* unary = dynamic_cast<const UnaryExpr*>(&expression)) {
            std::string op = unary->op == TokenKind::Bang ? "!" : "-";
            return "(" + op + expr(*unary->operand) + ")";
        }
        if (auto* binary = dynamic_cast<const BinaryExpr*>(&expression)) {
            std::string op;
            switch (binary->op) {
                case TokenKind::Plus: op = "+"; break; case TokenKind::Minus: op = "-"; break;
                case TokenKind::Star: op = "*"; break; case TokenKind::Slash: op = "/"; break;
                case TokenKind::Percent: op = "%"; break; case TokenKind::EqualEqual: op = "=="; break;
                case TokenKind::BangEqual: op = "!="; break; case TokenKind::Less: op = "<"; break;
                case TokenKind::LessEqual: op = "<="; break; case TokenKind::Greater: op = ">"; break;
                case TokenKind::GreaterEqual: op = ">="; break;
                case TokenKind::AndAnd: op = "&&"; break; case TokenKind::OrOr: op = "||"; break;
                default: op = "?"; break;
            }
            return "(" + expr(*binary->left) + " " + op + " " + expr(*binary->right) + ")";
        }
        if (auto* call = dynamic_cast<const CallExpr*>(&expression)) {
            std::ostringstream out;
            out << call->name << "(";
            for (size_t i = 0; i < call->arguments.size(); ++i) {
                if (i) out << ", ";
                out << expr(*call->arguments[i]);
            }
            out << ")";
            return out.str();
        }
        return "0";
    }

    void generateStmt(const Stmt& stmt, int level) {
        if (auto* var = dynamic_cast<const VarDeclStmt*>(&stmt)) {
            indent(out_, level);
            out_ << cType(var->type) << " " << var->name;
            if (var->initializer) out_ << " = " << expr(*var->initializer);
            out_ << ";\n";
        } else if (auto* assign = dynamic_cast<const AssignStmt*>(&stmt)) {
            indent(out_, level); out_ << assign->name << " = " << expr(*assign->value) << ";\n";
        } else if (auto* exprStmt = dynamic_cast<const ExprStmt*>(&stmt)) {
            indent(out_, level);
            if (auto* call = dynamic_cast<const CallExpr*>(exprStmt->expression.get()); call && call->name == "print") {
                if (!call->arguments.empty()) printCall(*call);
            } else {
                out_ << expr(*exprStmt->expression) << ";\n";
            }
        } else if (auto* block = dynamic_cast<const BlockStmt*>(&stmt)) {
            indent(out_, level); out_ << "{\n";
            for (const auto& child : block->statements) generateStmt(*child, level + 1);
            indent(out_, level); out_ << "}\n";
        } else if (auto* ifStmt = dynamic_cast<const IfStmt*>(&stmt)) {
            indent(out_, level); out_ << "if (" << expr(*ifStmt->condition) << ") ";
            if (dynamic_cast<const BlockStmt*>(ifStmt->thenBranch.get())) {
                out_ << "{\n";
                auto* block = dynamic_cast<const BlockStmt*>(ifStmt->thenBranch.get());
                for (const auto& child : block->statements) generateStmt(*child, level + 1);
                indent(out_, level); out_ << "}";
            } else {
                out_ << "{\n"; generateStmt(*ifStmt->thenBranch, level + 1); indent(out_, level); out_ << "}";
            }
            if (ifStmt->elseBranch) {
                out_ << " else ";
                if (dynamic_cast<const BlockStmt*>(ifStmt->elseBranch.get())) {
                    out_ << "{\n";
                    auto* block = dynamic_cast<const BlockStmt*>(ifStmt->elseBranch.get());
                    for (const auto& child : block->statements) generateStmt(*child, level + 1);
                    indent(out_, level); out_ << "}";
                } else {
                    out_ << "{\n"; generateStmt(*ifStmt->elseBranch, level + 1); indent(out_, level); out_ << "}";
                }
            }
            out_ << "\n";
        } else if (auto* loop = dynamic_cast<const WhileStmt*>(&stmt)) {
            indent(out_, level); out_ << "while (" << expr(*loop->condition) << ") {\n";
            if (auto* block = dynamic_cast<const BlockStmt*>(loop->body.get())) {
                for (const auto& child : block->statements) generateStmt(*child, level + 1);
            } else generateStmt(*loop->body, level + 1);
            indent(out_, level); out_ << "}\n";
        } else if (auto* ret = dynamic_cast<const ReturnStmt*>(&stmt)) {
            indent(out_, level); out_ << "return";
            if (ret->value) out_ << " " << expr(*ret->value);
            out_ << ";\n";
        } else if (auto* fn = dynamic_cast<const FunctionStmt*>(&stmt)) {
            indent(out_, level);
            out_ << cType(fn->returnType) << " " << fn->name << "(";
            for (size_t i = 0; i < fn->parameters.size(); ++i) {
                if (i) out_ << ", ";
                out_ << cType(fn->parameters[i].type) << " " << fn->parameters[i].name;
            }
            out_ << ") {\n";
            for (const auto& child : fn->body) generateStmt(*child, level + 1);
            indent(out_, level); out_ << "}\n\n";
        }
    }

    void printCall(const CallExpr& call) {
        const Expr& argument = *call.arguments.front();
        ValueType argumentType = ValueType::Int;
        if (dynamic_cast<const LiteralExpr*>(&argument)) {
            argumentType = dynamic_cast<const LiteralExpr*>(&argument)->type;
        } else if (auto* variable = dynamic_cast<const VariableExpr*>(&argument)) {
            auto found = types_.find(variable->name);
            if (found != types_.end()) argumentType = found->second;
        } else if (dynamic_cast<const BinaryExpr*>(&argument)) {
            auto* binary = dynamic_cast<const BinaryExpr*>(&argument);
            if (binary->op == TokenKind::EqualEqual || binary->op == TokenKind::BangEqual ||
                binary->op == TokenKind::Less || binary->op == TokenKind::LessEqual ||
                binary->op == TokenKind::Greater || binary->op == TokenKind::GreaterEqual ||
                binary->op == TokenKind::AndAnd || binary->op == TokenKind::OrOr) argumentType = ValueType::Bool;
            else if (auto* leftLiteral = dynamic_cast<const LiteralExpr*>(binary->left.get())) {
                if (leftLiteral->type == ValueType::Float) argumentType = ValueType::Float;
            } else if (auto* leftVariable = dynamic_cast<const VariableExpr*>(binary->left.get())) {
                auto found = types_.find(leftVariable->name);
                if (found != types_.end()) argumentType = found->second;
            }
        } else if (auto* callExpr = dynamic_cast<const CallExpr*>(&argument)) {
            auto found = functionTypes_.find(callExpr->name);
            if (found != functionTypes_.end()) argumentType = found->second;
        } else if (dynamic_cast<const UnaryExpr*>(&argument)) {
            auto* unary = dynamic_cast<const UnaryExpr*>(&argument);
            if (unary->op == TokenKind::Bang) argumentType = ValueType::Bool;
        }
        if (argumentType == ValueType::String) out_ << "printf(\"%s\\n\", " << expr(argument) << ");\n";
        else if (argumentType == ValueType::Float) out_ << "printf(\"%g\\n\", " << expr(argument) << ");\n";
        else if (argumentType == ValueType::Bool) out_ << "printf(\"%s\\n\", " << expr(argument) << " ? \"true\" : \"false\");\n";
        else out_ << "printf(\"%lld\\n\", " << expr(argument) << ");\n";
    }
};
} // namespace

std::string CCodeGenerator::generate(const Program& program) {
    Generator generator;
    return generator.generate(program);
}

} // namespace minicc
