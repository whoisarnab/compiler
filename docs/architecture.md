# Architecture

MiniCC is organized as one library and one CLI executable.

- `Lexer`: converts source text into typed tokens and records positions.
- `Parser`: performs recursive-descent parsing and constructs a polymorphic AST.
- `SemanticAnalyzer`: maintains symbol scopes and function signatures, validates types and control-flow returns.
- `IRGenerator`: emits readable three-address-style instructions, labels, and function markers.
- `CCodeGenerator`: translates validated AST nodes into portable C.
- `main.cpp`: coordinates source loading and CLI modes.

Memory ownership uses `std::unique_ptr` for AST nodes and vectors for tokens, diagnostics, and IR instructions. There is no global mutable compiler state.
