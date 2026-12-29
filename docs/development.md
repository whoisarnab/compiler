# Development Guide

## Build

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Add a language feature

1. Update tokenization in `Lexer`.
2. Extend parsing and AST node types.
3. Add semantic rules and scope/function handling.
4. Emit IR instructions.
5. Translate the AST to C.
6. Add focused valid and invalid tests.

## Test command

```sh
./build/minicc_tests
```

Generated C can also be inspected with `--compile` or compiled manually with `cc`.
