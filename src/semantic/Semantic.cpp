#include "minicc/Semantic.hpp"

#include <optional>
#include <string>

namespace minicc {

namespace {
struct Symbol { ValueType type; bool isConst; Position position; };
struct FunctionSymbol { ValueType returnType; std::vector<ValueType> parameterTypes; Position position; };

class Analyzer {
public:
    explicit Analyzer(Diagnostics& diagnostics) : diagnostics_(diagnostics) {}

    void analyze(const Program& program) {
        scopes_.emplace_back();
        for (const auto& stmt : program.statements) {
            if (auto* fn = dynamic_cast<const FunctionStmt*>(stmt.get())) {
                registerFunction(*fn);
            }
        }
        for (const auto& stmt : program.statements) analyzeStmt(*stmt, false);
        scopes_.pop_back();
    }

private:
    Diagnostics& diagnostics_;
    std::vector<std::unordered_map<std::string, Symbol>> scopes_;
    std::unordered_map<std::string, FunctionSymbol> functions_;
    std::string currentFunction_;
    ValueType currentReturn_{ValueType::Void};

    void registerFunction(const FunctionStmt& fn) {
        if (functions_.contains(fn.name)) {
            diagnostics_.error(fn.position, "duplicate function '" + fn.name + "'");
            return;
        }
        std::vector<ValueType> types;
        types.reserve(fn.parameters.size());
        for (const auto& parameter : fn.parameters) types.push_back(parameter.type);
        functions_[fn.name] = FunctionSymbol{fn.returnType, std::move(types), fn.position};
    }

    Symbol* find(const std::string& name) {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) return &found->second;
        }
        return nullptr;
    }

    bool declare(const std::string& name, ValueType type, bool isConst, Position position) {
        auto& scope = scopes_.back();
        if (scope.contains(name)) {
            diagnostics_.error(position, "duplicate declaration '" + name + "'");
            return false;
        }
        scope[name] = Symbol{type, isConst, position};
        return true;
    }

    void analyzeStmt(const Stmt& stmt, bool inLoop) {
        if (auto* var = dynamic_cast<const VarDeclStmt*>(&stmt)) {
            ValueType initializerType = var->initializer ? analyzeExpr(*var->initializer) : ValueType::Void;
            if (initializerType != ValueType::Void && !compatible(var->type, initializerType)) {
                diagnostics_.error(var->position, "cannot initialize " + typeName(var->type) +
                                                  " variable '" + var->name + "' with " + typeName(initializerType));
            }
            declare(var->name, var->type, var->isConst, var->position);
        } else if (auto* assign = dynamic_cast<const AssignStmt*>(&stmt)) {
            Symbol* symbol = find(assign->name);
            if (!symbol) {
                diagnostics_.error(assign->position, "undefined variable '" + assign->name + "'");
            } else {
                if (symbol->isConst) diagnostics_.error(assign->position, "cannot assign to constant '" + assign->name + "'");
                ValueType valueType = analyzeExpr(*assign->value);
                if (!compatible(symbol->type, valueType)) {
                    diagnostics_.error(assign->position, "cannot assign " + typeName(valueType) +
                                                      " to " + typeName(symbol->type) + " variable '" + assign->name + "'");
                }
            }
        } else if (auto* expr = dynamic_cast<const ExprStmt*>(&stmt)) {
            analyzeExpr(*expr->expression);
        } else if (auto* block = dynamic_cast<const BlockStmt*>(&stmt)) {
            scopes_.emplace_back();
            for (const auto& child : block->statements) analyzeStmt(*child, inLoop);
            scopes_.pop_back();
        } else if (auto* ifStmt = dynamic_cast<const IfStmt*>(&stmt)) {
            ValueType condition = analyzeExpr(*ifStmt->condition);
            if (condition != ValueType::Bool) diagnostics_.error(ifStmt->position, "if condition must be bool");
            analyzeStmt(*ifStmt->thenBranch, inLoop);
            if (ifStmt->elseBranch) analyzeStmt(*ifStmt->elseBranch, inLoop);
        } else if (auto* loop = dynamic_cast<const WhileStmt*>(&stmt)) {
            ValueType condition = analyzeExpr(*loop->condition);
            if (condition != ValueType::Bool) diagnostics_.error(loop->position, "while condition must be bool");
            analyzeStmt(*loop->body, true);
        } else if (auto* ret = dynamic_cast<const ReturnStmt*>(&stmt)) {
            ValueType type = ret->value ? analyzeExpr(*ret->value) : ValueType::Void;
            if (!compatible(currentReturn_, type)) {
                diagnostics_.error(ret->position, "return type mismatch: expected " +
                                                  typeName(currentReturn_) + ", got " + typeName(type));
            }
        } else if (auto* fn = dynamic_cast<const FunctionStmt*>(&stmt)) {
            scopes_.emplace_back();
            for (const auto& parameter : fn->parameters) {
                declare(parameter.name, parameter.type, false, parameter.position);
            }
            std::string previousFunction = currentFunction_;
            ValueType previousReturn = currentReturn_;
            currentFunction_ = fn->name;
            currentReturn_ = fn->returnType;
            for (const auto& child : fn->body) analyzeStmt(*child, false);
            currentFunction_ = previousFunction;
            currentReturn_ = previousReturn;
            scopes_.pop_back();
        }
    }

    ValueType analyzeExpr(const Expr& expr) {
        if (auto* literal = dynamic_cast<const LiteralExpr*>(&expr)) return literal->type;
        if (auto* variable = dynamic_cast<const VariableExpr*>(&expr)) {
            Symbol* symbol = find(variable->name);
            if (!symbol) {
                diagnostics_.error(variable->position, "undefined variable '" + variable->name + "'");
                return ValueType::Void;
            }
            return symbol->type;
        }
        if (auto* unary = dynamic_cast<const UnaryExpr*>(&expr)) {
            ValueType type = analyzeExpr(*unary->operand);
            if (unary->op == TokenKind::Bang) {
                if (type != ValueType::Bool) diagnostics_.error(unary->position, "'!' requires bool");
                return type == ValueType::Bool ? ValueType::Bool : ValueType::Void;
            }
            if (unary->op == TokenKind::Minus) {
                if (type == ValueType::Int || type == ValueType::Float) return type;
                diagnostics_.error(unary->position, "unary '-' requires a numeric operand");
                return ValueType::Void;
            }
        }
        if (auto* binary = dynamic_cast<const BinaryExpr*>(&expr)) {
            ValueType left = analyzeExpr(*binary->left);
            ValueType right = analyzeExpr(*binary->right);
            if (binary->op == TokenKind::AndAnd || binary->op == TokenKind::OrOr) {
                if (left == ValueType::Bool && right == ValueType::Bool) return ValueType::Bool;
                diagnostics_.error(binary->position, "logical operators require bool operands");
                return ValueType::Void;
            }
            if (binary->op == TokenKind::EqualEqual || binary->op == TokenKind::BangEqual ||
                binary->op == TokenKind::Less || binary->op == TokenKind::LessEqual ||
                binary->op == TokenKind::Greater || binary->op == TokenKind::GreaterEqual) {
                if (!compatible(left, right)) diagnostics_.error(binary->position, "comparison operands have incompatible types");
                return ValueType::Bool;
            }
            if (left == right && (left == ValueType::Int || left == ValueType::Float)) return left;
            if (left == ValueType::Float && right == ValueType::Int) return ValueType::Float;
            if (left == ValueType::Int && right == ValueType::Float) return ValueType::Float;
            if (left == ValueType::String && right == ValueType::String && binary->op == TokenKind::Plus) return ValueType::String;
            diagnostics_.error(binary->position, "invalid operands for binary operator");
            return ValueType::Void;
        }
        if (auto* call = dynamic_cast<const CallExpr*>(&expr)) {
            if (call->name == "print") {
                if (call->arguments.size() != 1) diagnostics_.error(call->position, "print() expects exactly one argument");
                else analyzeExpr(*call->arguments.front());
                return ValueType::Void;
            }
            auto found = functions_.find(call->name);
            if (found == functions_.end()) {
                diagnostics_.error(call->position, "undefined function '" + call->name + "'");
                return ValueType::Void;
            }
            std::vector<ValueType> actual;
            for (const auto& argument : call->arguments) actual.push_back(analyzeExpr(*argument));
            if (actual.size() != found->second.parameterTypes.size()) {
                diagnostics_.error(call->position, "function '" + call->name + "' expects " +
                                                  std::to_string(found->second.parameterTypes.size()) +
                                                  " arguments, got " + std::to_string(actual.size()));
            } else {
                for (size_t i = 0; i < actual.size(); ++i) {
                    if (!compatible(found->second.parameterTypes[i], actual[i])) {
                        diagnostics_.error(call->position, "argument " + std::to_string(i + 1) +
                                                          " to '" + call->name + "' has incompatible type");
                    }
                }
            }
            return found->second.returnType;
        }
        return ValueType::Void;
    }

    static bool compatible(ValueType target, ValueType source) {
        if (target == source) return true;
        return target == ValueType::Float && source == ValueType::Int;
    }
};

} // namespace

bool SemanticAnalyzer::analyze(const Program& program, Diagnostics& diagnostics) {
    Analyzer analyzer(diagnostics);
    analyzer.analyze(program);
    return diagnostics.empty();
}

} // namespace minicc
