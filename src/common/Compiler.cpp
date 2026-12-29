#include "minicc/Compiler.hpp"

#include "minicc/Ast.hpp"
#include "minicc/CodeGen.hpp"
#include "minicc/IR.hpp"
#include "minicc/Parser.hpp"
#include "minicc/Semantic.hpp"

namespace minicc {

namespace {
void appendDiagnostics(std::vector<Diagnostic>& destination, const Diagnostics& source) {
    const auto& entries = source.entries();
    destination.insert(destination.end(), entries.begin(), entries.end());
}
} // namespace

CompilationResult compileSource(const std::string& source, const std::string& fileName) {
    CompilationResult result;

    Diagnostics lexerDiagnostics;
    Lexer lexer(source, fileName);
    result.tokens = lexer.tokenize(lexerDiagnostics);
    appendDiagnostics(result.diagnostics, lexerDiagnostics);
    if (!lexerDiagnostics.empty()) return result;

    Diagnostics parserDiagnostics;
    Parser parser(result.tokens, fileName);
    auto program = parser.parse(parserDiagnostics);
    appendDiagnostics(result.diagnostics, parserDiagnostics);
    if (!parserDiagnostics.empty()) return result;

    result.ast = astToString(*program);

    Diagnostics semanticDiagnostics;
    SemanticAnalyzer semantic;
    const bool semanticallyValid = semantic.analyze(*program, semanticDiagnostics);
    appendDiagnostics(result.diagnostics, semanticDiagnostics);
    result.semanticStatus = semanticallyValid ? "passed" : "failed";

    IRGenerator ir;
    result.ir = irToString(ir.generate(*program));

    if (semanticallyValid) {
        CCodeGenerator codeGenerator;
        result.generatedC = codeGenerator.generate(*program);
        result.success = true;
    }
    return result;
}

} // namespace minicc
