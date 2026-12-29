#include "minicc/Ast.hpp"
#include "minicc/CodeGen.hpp"
#include "minicc/Common.hpp"
#include "minicc/IR.hpp"
#include "minicc/Lexer.hpp"
#include "minicc/Parser.hpp"
#include "minicc/Semantic.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace minicc;

static int failures = 0;

static void check(bool condition, const std::string& name) {
    if (condition) std::cout << "[PASS] " << name << '\n';
    else { std::cerr << "[FAIL] " << name << '\n'; ++failures; }
}

static std::unique_ptr<Program> compileSource(const std::string& source, const std::string& file, Diagnostics& diagnostics) {
    Lexer lexer(source, file);
    auto tokens = lexer.tokenize(diagnostics);
    if (!diagnostics.empty()) return nullptr;
    Parser parser(std::move(tokens), file);
    auto program = parser.parse(diagnostics);
    if (!diagnostics.empty()) return nullptr;
    SemanticAnalyzer semantic;
    if (!semantic.analyze(*program, diagnostics)) return nullptr;
    return program;
}

int main() {
    {
        Diagnostics diagnostics;
        Lexer lexer("let x: int = 10 + 20;", "lexer.ml");
        auto tokens = lexer.tokenize(diagnostics);
        check(diagnostics.empty() && tokens.size() == 10, "Lexer tokenizes declarations and operators");
    }
    {
        Diagnostics diagnostics;
        Lexer lexer("let x: int = \"oops", "error.ml");
        lexer.tokenize(diagnostics);
        check(!diagnostics.empty() && diagnostics.formatted().find("unterminated") != std::string::npos,
              "Lexer reports unterminated strings");
    }
    {
        Diagnostics diagnostics;
        auto program = compileSource("let x: int = 2 * (3 + 4); print(x);", "precedence.ml", diagnostics);
        check(diagnostics.empty() && program && astToString(*program).find("Binary") != std::string::npos,
              "Parser builds AST and semantic analysis accepts valid expressions");
    }
    {
        Diagnostics diagnostics;
        auto program = compileSource("let x: int = true;", "types.ml", diagnostics);
        check(!diagnostics.empty() && diagnostics.formatted().find("cannot initialize") != std::string::npos,
              "Semantic analysis rejects incompatible declarations");
    }
    {
        Diagnostics diagnostics;
        auto program = compileSource("let x: int = 1; let x: int = 2;", "duplicate.ml", diagnostics);
        check(!diagnostics.empty() && diagnostics.formatted().find("duplicate declaration") != std::string::npos,
              "Semantic analysis rejects duplicate declarations");
    }
    {
        Diagnostics diagnostics;
        auto program = compileSource("let x: int = 10; let y: int = 20; let z: int = x + y; print(z);",
                                     "codegen.ml", diagnostics);
        check(program != nullptr, "Valid program passes semantic analysis");
        if (program) {
            CCodeGenerator codegen;
            std::string cSource = codegen.generate(*program);
            check(cSource.find("int main") != std::string::npos && cSource.find("printf") != std::string::npos,
                  "C code generator emits main and output");

            IRGenerator ir;
            std::string irText = irToString(ir.generate(*program));
            check(irText.find("decl z") != std::string::npos, "IR generator emits declarations");

            auto cPath = std::filesystem::temp_directory_path() / "minicc_test.c";
            auto exePath = std::filesystem::temp_directory_path() / "minicc_test";
            std::ofstream output(cPath);
            output << cSource;
            output.close();
            std::string command = "cc \"" + cPath.string() + "\" -o \"" + exePath.string() + "\"";
            check(std::system(command.c_str()) == 0, "Generated C compiles with the system compiler");
            if (std::system(command.c_str()) == 0) {
                std::string runCommand = "\"" + exePath.string() + "\"";
                check(std::system(runCommand.c_str()) == 0, "Generated C executable runs");
            }
            std::error_code ec;
            std::filesystem::remove(cPath, ec);
            std::filesystem::remove(exePath, ec);
        }
    }
    {
        Diagnostics diagnostics;
        auto program = compileSource(
            "fn add(a: int, b: int): int { return a + b; } let x: int = add(2, 3); print(x);",
            "function.ml", diagnostics);
        check(diagnostics.empty() && program != nullptr, "Functions, parameters, returns, and calls work together");
    }
    {
        Diagnostics diagnostics;
        Lexer lexer("let x: int = 1; if (x > 0) { print(x); } else { print(0); }", "control.ml");
        auto tokens = lexer.tokenize(diagnostics);
        Parser parser(std::move(tokens), "control.ml");
        auto program = parser.parse(diagnostics);
        check(diagnostics.empty() && program != nullptr, "Parser handles nested control-flow blocks");
    }
    {
        Diagnostics diagnostics;
        auto program = compileSource("fn bad(): int { return true; }", "return.ml", diagnostics);
        check(!diagnostics.empty() && diagnostics.formatted().find("return type mismatch") != std::string::npos,
              "Semantic analysis rejects incorrect return types");
    }

    std::cout << "Failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
