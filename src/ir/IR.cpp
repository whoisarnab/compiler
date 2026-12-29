#include "minicc/IR.hpp"

#include <sstream>

namespace minicc {

namespace {
class Generator {
public:
    void generate(const Program& program) {
        instructions_.push_back({"; MiniCC intermediate representation"});
        for (const auto& stmt : program.statements) generateStmt(*stmt);
    }
    std::vector<IRInstruction> take() { return std::move(instructions_); }

private:
    std::vector<IRInstruction> instructions_;
    int temp_{0};
    int label_{0};

    std::string nextTemp() { return "t" + std::to_string(temp_++); }
    std::string nextLabel(const std::string& base) { return base + std::to_string(label_++); }

    std::string generateExpr(const Expr& expr) {
        if (auto* literal = dynamic_cast<const LiteralExpr*>(&expr)) return literal->value;
        if (auto* variable = dynamic_cast<const VariableExpr*>(&expr)) return variable->name;
        if (auto* unary = dynamic_cast<const UnaryExpr*>(&expr)) {
            std::string operand = generateExpr(*unary->operand);
            std::string temp = nextTemp();
            instructions_.push_back({temp + " = " + (unary->op == TokenKind::Bang ? "! " : "- ") + operand});
            return temp;
        }
        if (auto* binary = dynamic_cast<const BinaryExpr*>(&expr)) {
            std::string left = generateExpr(*binary->left);
            std::string right = generateExpr(*binary->right);
            std::string temp = nextTemp();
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
            instructions_.push_back({temp + " = " + left + " " + op + " " + right});
            return temp;
        }
        if (auto* call = dynamic_cast<const CallExpr*>(&expr)) {
            std::string temp = nextTemp();
            std::ostringstream out;
            out << temp << " = call " << call->name << "(";
            for (size_t i = 0; i < call->arguments.size(); ++i) {
                if (i) out << ", ";
                out << generateExpr(*call->arguments[i]);
            }
            out << ")";
            instructions_.push_back({out.str()});
            return temp;
        }
        return "?";
    }

    void generateStmt(const Stmt& stmt) {
        if (auto* var = dynamic_cast<const VarDeclStmt*>(&stmt)) {
            std::string value = var->initializer ? generateExpr(*var->initializer) : "?";
            instructions_.push_back({"decl " + var->name + ": " + typeName(var->type) + " = " + value});
        } else if (auto* assign = dynamic_cast<const AssignStmt*>(&stmt)) {
            instructions_.push_back({assign->name + " = " + generateExpr(*assign->value)});
        } else if (auto* expr = dynamic_cast<const ExprStmt*>(&stmt)) {
            instructions_.push_back({"expr " + generateExpr(*expr->expression)});
        } else if (auto* block = dynamic_cast<const BlockStmt*>(&stmt)) {
            instructions_.push_back({"{"});
            for (const auto& child : block->statements) generateStmt(*child);
            instructions_.push_back({"}"});
        } else if (auto* ifStmt = dynamic_cast<const IfStmt*>(&stmt)) {
            std::string condition = generateExpr(*ifStmt->condition);
            std::string elseLabel = nextLabel("else");
            std::string endLabel = nextLabel("endif");
            instructions_.push_back({"ifFalse " + condition + " goto " + elseLabel});
            generateStmt(*ifStmt->thenBranch);
            instructions_.push_back({"goto " + endLabel});
            instructions_.push_back({elseLabel + ":"});
            if (ifStmt->elseBranch) generateStmt(*ifStmt->elseBranch);
            instructions_.push_back({endLabel + ":"});
        } else if (auto* loop = dynamic_cast<const WhileStmt*>(&stmt)) {
            std::string start = nextLabel("while");
            std::string end = nextLabel("endwhile");
            instructions_.push_back({start + ":"});
            std::string condition = generateExpr(*loop->condition);
            instructions_.push_back({"ifFalse " + condition + " goto " + end});
            generateStmt(*loop->body);
            instructions_.push_back({"goto " + start});
            instructions_.push_back({end + ":"});
        } else if (auto* ret = dynamic_cast<const ReturnStmt*>(&stmt)) {
            instructions_.push_back({"return " + (ret->value ? generateExpr(*ret->value) : "")});
        } else if (auto* fn = dynamic_cast<const FunctionStmt*>(&stmt)) {
            instructions_.push_back({"function " + fn->name + ": " + typeName(fn->returnType)});
            for (const auto& child : fn->body) generateStmt(*child);
            instructions_.push_back({"end_function " + fn->name});
        }
    }
};
} // namespace

std::vector<IRInstruction> IRGenerator::generate(const Program& program) {
    Generator generator;
    generator.generate(program);
    return generator.take();
}

std::string irToString(const std::vector<IRInstruction>& instructions) {
    std::ostringstream out;
    for (const auto& instruction : instructions) out << instruction.text << '\n';
    return out.str();
}

} // namespace minicc
