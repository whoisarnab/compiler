# Compilation Pipeline

1. **Source loading:** `main.cpp` reads the MiniLang source file.
2. **Lexing:** `Lexer` produces tokens with file, line, and column positions.
3. **Parsing:** `Parser` uses recursive descent and precedence climbing to create `Ast::Program`.
4. **AST:** nodes represent literals, variables, expressions, declarations, blocks, control flow, functions, calls, and returns.
5. **Semantic analysis:** declarations, scopes, function signatures, calls, assignments, and types are validated.
6. **IR:** `IRGenerator` emits labeled, three-address-style textual instructions.
7. **C generation:** `CCodeGenerator` translates the AST into portable C.
8. **Execution:** the CLI invokes the system C compiler and runs the generated executable.
