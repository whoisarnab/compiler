# MiniCC

MiniCC is a complete educational C++20 compiler for **MiniLang**, a small readable language. It implements lexing, recursive-descent parsing, AST construction, semantic analysis, IR generation, C code generation, and a command-line interface.

## Features

- Integer, floating-point, boolean, and string types
- Variables and constants
- Arithmetic and logical operators
- `if` / `else` and `while`
- Functions, parameters, calls, and return checking
- Built-in `print()`
- Source locations in diagnostics
- C as a documented target backend
- Custom test executable and CTest integration
- Optional C++ HTTP API for a separate static web playground

## Build

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The API build fetches pinned cpp-httplib and nlohmann/json sources with CMake FetchContent. Disable it with `-DMINICC_BUILD_API=OFF` to build only the compiler CLI and core tests.

## Usage

```sh
./build/minicc examples/hello.ml
./build/minicc --tokens examples/hello.ml
./build/minicc --ast examples/hello.ml
./build/minicc --ir examples/hello.ml
./build/minicc --compile examples/hello.ml
./build/minicc --version
./build/minicc --help
```

The default workflow generates temporary C code, invokes the system C compiler, runs the executable, and removes temporary files. `--compile` writes `examples/hello.c` beside the source.

## MiniLang example

```minilang
fn add(a: int, b: int): int {
    return a + b;
}

let result: int = add(10, 32);
print(result);
```

Supported syntax includes typed declarations, assignments, operators, blocks, `if` / `else`, `while`, and `fn name(parameters): returnType { ... }`.

## Architecture

```text
Source
  -> Lexer
  -> Parser
  -> AST
  -> Semantic Analyzer
  -> IR Generator
  -> C Code Generator
  -> System C Compiler
  -> Execution
```

The implementation is separated into `lexer`, `parser`, `ast`, `semantic`, `ir`, `codegen`, and `common` modules.

## Web playground API

The separately deployable `minicc-api` executable provides versioned JSON endpoints under `/api/v1` and compatibility aliases under `/api`. It invokes the same in-process MiniCC compiler core as the CLI; the API never runs generated programs. Configure its bind address and allowed browser origin through `MINICC_HOST`, `MINICC_PORT`, and `MINICC_CORS_ORIGIN`. See [docs/web-api.md](docs/web-api.md) for routes, schemas, local testing, security notes, and deployment guidance. The GitHub Pages frontend is intentionally a separate project and should use a deployment-time API base URL.

The compiler-only playground example is in [web/](web/). The portfolio-ready page is in [minicc/](minicc/), with local and GitHub Pages copy-in instructions in [minicc/README.md](minicc/README.md). Both are plain HTML, CSS, and vanilla JavaScript and call the actual API.

## Tests

The test executable is built with MiniCC and registered with CTest. It verifies tokenization, lexical errors, AST/operator parsing, semantic errors, functions, control flow, IR output, C generation, and generated-C compilation/execution.

## Examples

| File | Demonstrates |
|---|---|
| `examples/hello.ml` | Strings and print |
| `examples/arithmetic.ml` | Arithmetic and precedence |
| `examples/conditions.ml` | If/else |
| `examples/loops.ml` | While loops |
| `examples/functions.ml` | Functions and calls |

## Known limitations

- MiniCC generates C rather than native machine code.
- Strings are represented as C string literals.
- There is no explicit heap, arrays, structs, modules, or import system.
- Input support is not implemented.
- Comments and escape sequences beyond `\n`, `\t`, `\"`, and `\\` are not supported.
- Constant declarations are parsed and checked but no separate runtime storage exists.

## Future improvements

- Add source comments and additional string escape sequences
- Add typed arrays and structs
- Add basic constant folding and optimization
- Add interactive input
- Emit LLVM IR or native code
- Add IDE/LSP diagnostics and breakpoint support
