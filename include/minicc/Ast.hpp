#pragma once

#include "minicc/Common.hpp"
#include "minicc/Lexer.hpp"

#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace minicc {

struct Expr {
    Position position;
    virtual ~Expr() = default;
};
using ExprPtr = std::unique_ptr<Expr>;

struct LiteralExpr : Expr {
    ValueType type;
    std::string value;
};
struct VariableExpr : Expr { std::string name; };
struct UnaryExpr : Expr { TokenKind op; ExprPtr operand; };
struct BinaryExpr : Expr { ExprPtr left; TokenKind op; ExprPtr right; };
struct CallExpr : Expr { std::string name; std::vector<ExprPtr> arguments; };

struct Stmt {
    Position position;
    virtual ~Stmt() = default;
};
using StmtPtr = std::unique_ptr<Stmt>;

struct VarDeclStmt : Stmt {
    bool isConst{false};
    std::string name;
    ValueType type;
    ExprPtr initializer;
};
struct ExprStmt : Stmt { ExprPtr expression; };
struct AssignStmt : Stmt { std::string name; ExprPtr value; };
struct BlockStmt : Stmt { std::vector<StmtPtr> statements; };
struct IfStmt : Stmt { ExprPtr condition; StmtPtr thenBranch; StmtPtr elseBranch; };
struct WhileStmt : Stmt { ExprPtr condition; StmtPtr body; };
struct ReturnStmt : Stmt { ExprPtr value; };
struct Parameter { std::string name; ValueType type; Position position; };
struct FunctionStmt : Stmt {
    std::string name;
    std::vector<Parameter> parameters;
    ValueType returnType;
    std::vector<StmtPtr> body;
};

struct Program {
    std::vector<StmtPtr> statements;
};

std::string astToString(const Program& program);

} // namespace minicc
