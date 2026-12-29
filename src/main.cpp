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

using namespace minicc;

namespace {

void printHelp() {
    std::cout
        << "MiniCC 1.0.0 - an educational compiler for MiniLang\n\n"
        << "Usage:\n"
        << "  minicc <file.ml>\n"
        << "  minicc --compile <file.ml>\n"
        << "  minicc --tokens <file.ml>\n"
        << "  minicc --ast <file.ml>\n"
        << "  minicc --ir <file.ml>\n"
        << "  minicc --version\n"
        << "  minicc --help\n";
}

std::optional<std::string> readFile(const std::string& path, Diagnostics& diagnostics) {
    std::ifstream input(path);
    if (!input) {
        diagnostics.error(Position{path, 1, 1}, "could not open source file");
        return std::nullopt;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

enum class TokenKindName;

const char* tokenName(TokenKind kind) {
    switch (kind) {
        case TokenKind::Identifier: return "IDENTIFIER";
        case TokenKind::IntLiteral: return "INT";
        case TokenKind::FloatLiteral: return "FLOAT";
        case TokenKind::StringLiteral: return "STRING";
        case TokenKind::Let: return "LET";
        case TokenKind::Const: return "CONST";
        case TokenKind::If: return "IF";
        case TokenKind::Else: return "ELSE";
        case TokenKind::While: return "WHILE";
        case TokenKind::Function: return "FN";
        case TokenKind::Return: return "RETURN";
        case TokenKind::Print: return "PRINT";
        case TokenKind::IntType: return "INT_TYPE";
        case TokenKind::FloatType: return "FLOAT_TYPE";
        case TokenKind::BoolType: return "BOOL_TYPE";
        case TokenKind::StringType: return "STRING_TYPE";
        case TokenKind::VoidType: return "VOID_TYPE";
        case TokenKind::True: return "TRUE";
        case TokenKind::False: return "FALSE";
        case TokenKind::LeftParen: return "(";
        case TokenKind::RightParen: return ")";
        case TokenKind::LeftBrace: return "{";
        case TokenKind::RightBrace: return "}";
        case TokenKind::Semicolon: return ";";
        case TokenKind::Colon: return ":";
        case TokenKind::Comma: return ",";
        case TokenKind::Plus: return "+";
        case TokenKind::Minus: return "-";
        case TokenKind::Star: return "*";
        case TokenKind::Slash: return "/";
        case TokenKind::Percent: return "%";
        case TokenKind::Equal: return "=";
        case TokenKind::EqualEqual: return "==";
        case TokenKind::Bang: return "!";
        case TokenKind::BangEqual: return "!=";
        case TokenKind::Less: return "<";
        case TokenKind::LessEqual: return "<=";
        case TokenKind::Greater: return ">";
        case TokenKind::GreaterEqual: return ">=";
        case TokenKind::AndAnd: return "&&";
        case TokenKind::OrOr: return "||";
        case TokenKind::End: return "EOF";
        case TokenKind::Invalid: return "INVALID";
    }
    return "?";
}

bool printDiagnostics(Diagnostics& diagnostics) {
    if (diagnostics.empty()) return false;
    std::cout << diagnostics.formatted();
    return true;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        printHelp();
        return 1;
    }
    std::string option;
    std::string path;
    if (argc == 2) {
        option = argv[1][0] == '-' ? argv[1] : "run";
        path = argv[1][0] == '-' ? "" : argv[1];
    } else {
        option = argv[1];
        path = argv[2];
    }
    if (option == "--help") { printHelp(); return 0; }
    if (option == "--version") { std::cout << "MiniCC 1.0.0\n"; return 0; }
    if (option == "--help" || option == "-h") { printHelp(); return 0; }
    if (path.empty()) { std::cerr << "error: missing source file\n"; return 1; }

    Diagnostics diagnostics;
    auto source = readFile(path, diagnostics);
    if (!source) { printDiagnostics(diagnostics); return 1; }
    Lexer lexer(*source, path);
    std::vector<Token> tokens = lexer.tokenize(diagnostics);
    if (!diagnostics.empty()) { printDiagnostics(diagnostics); return 1; }

    if (option == "--tokens") {
        for (const auto& token : tokens) {
            std::cout << token.position.toString() << " " << tokenName(token.kind);
            if (!token.text.empty()) std::cout << " '" << token.text << "'";
            std::cout << '\n';
        }
        return 0;
    }

    Parser parser(tokens, path);
    auto program = parser.parse(diagnostics);
    if (!diagnostics.empty()) { printDiagnostics(diagnostics); return 1; }

    SemanticAnalyzer semantic;
    if (!semantic.analyze(*program, diagnostics)) {
        printDiagnostics(diagnostics);
        return 1;
    }

    if (option == "--ast") {
        std::cout << astToString(*program) << '\n';
        return 0;
    }
    if (option == "--ir") {
        IRGenerator ir;
        std::cout << irToString(ir.generate(*program));
        return 0;
    }

    CCodeGenerator codegen;
    std::string cSource = codegen.generate(*program);
    std::filesystem::path sourcePath(path);
    std::filesystem::path cPath = sourcePath;
    cPath.replace_extension(".c");

    if (option == "--compile") {
        std::ofstream output(cPath);
        if (!output) {
            std::cerr << "error: could not write " << cPath << '\n';
            return 1;
        }
        output << cSource;
        std::cout << cPath << '\n';
        return 0;
    }

    std::filesystem::path tempDir = std::filesystem::temp_directory_path();
    std::string stem = sourcePath.stem().string();
    std::filesystem::path cTemp = tempDir / (stem + ".minicc.c");
    std::filesystem::path executable = tempDir / (stem + ".minicc");
    std::ofstream output(cTemp);
    if (!output) {
        std::cerr << "error: could not write temporary C source\n";
        return 1;
    }
    output << cSource;
    output.close();

    std::string compileCommand = "cc \"" + cTemp.string() + "\" -o \"" + executable.string() + "\"";
    if (std::system(compileCommand.c_str()) != 0) {
        std::cerr << "error: target C compiler failed\n";
        return 1;
    }
    int result = std::system(executable.string().c_str());
    std::error_code ec;
    std::filesystem::remove(cTemp, ec);
    std::filesystem::remove(executable, ec);
    return result;
}
