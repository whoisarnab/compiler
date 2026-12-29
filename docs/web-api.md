# MiniCC Web API

## Architecture

`minicc-api` is an independent HTTP executable. `src/api/ApiServer.cpp` validates HTTP/JSON requests and serializes responses; it calls `minicc::compileSource` in the shared compiler library. That pipeline uses the existing lexer, parser, AST formatter, semantic analyzer, IR generator, and C code generator. The API does not invoke the CLI and does not run generated C or MiniLang programs.

The static portfolio frontend is deployed separately (for example, on GitHub Pages). Configure the API base URL as frontend deployment configuration; MiniCC does not embed a production URL.
The frontend should display returned diagnostics, AST, IR, and C as text rather than inserting them as HTML.

## Endpoints

Canonical versioned API:

| Method | Path | Description |
|---|---|---|
| `POST` | `/api/v1/compile` | Compile through generated-C output; never execute |
| `POST` | `/api/v1/analyze` | Return compiler analysis results; never execute |
| `GET` | `/api/v1/health` | Report API availability and compiler version |
| `GET` | `/api/v1/version` | Report compiler, language, and API versions |

The corresponding `/api/compile`, `/api/analyze`, `/api/health`, and `/api/version` paths remain as compatibility aliases for v1. Responses carry `X-MiniCC-API-Version: v1`.

### Compile or analyze

Request body (Content-Type `application/json`):

```json
{
  "source": "let answer: int = 40 + 2;\nprint(answer);"
}
```

Successful response:

```json
{
  "success": true,
  "compiler_version": "1.0.0",
  "language_version": "1.0",
  "tokens": [
    {"type": "let", "lexeme": "let", "line": 1, "column": 1}
  ],
  "ast": "Program\n  VarDecl(answer: int)",
  "semantic": {"status": "passed"},
  "ir": "; MiniCC intermediate representation\nt0 = 40 + 2\n",
  "generated_c": "#include <stdio.h>...",
  "diagnostics": []
}
```

The example shows the response shape; actual tokens, AST, IR, and C are produced from the submitted source. Lexer/parser errors return `success: false` and the stages not reached are `null` or marked `not_run`. Semantic errors return the parsed AST and IR, semantic status `failed`, and `generated_c: null`. Compilation diagnostics contain line, column, and message; no server filesystem path is returned.

Empty source, malformed JSON, unsupported fields, and unsupported media types return structured JSON errors with 4xx status codes. Invalid MiniLang is a valid compilation request and returns HTTP 200 with `success: false`. Oversized bodies return 413. Requesting `"execute": true` returns 501; the API never emits execution output.

### Health and version

`GET /api/v1/health`:

```json
{"available": true, "compiler_version": "1.0.0", "api_version": "v1"}
```

`GET /api/v1/version`:

```json
{"compiler_version": "1.0.0", "language_version": "1.0", "api_version": "v1"}
```

## Local setup

Requirements: CMake 3.20+, C++20 compiler, and network access on the first CMake configure to fetch the pinned cpp-httplib and nlohmann/json releases. No separately installed GoogleTest is needed.

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The API binds to loopback by default:

```sh
MINICC_HOST=127.0.0.1 MINICC_PORT=8080 \
MINICC_CORS_ORIGIN=http://localhost:5173 ./build/minicc-api
```

Example requests:

```sh
curl http://127.0.0.1:8080/api/v1/health
curl http://127.0.0.1:8080/api/v1/version
curl -H 'Content-Type: application/json' \
  --data '{"source":"let n: int = 6 * 7; print(n);"}' \
  http://127.0.0.1:8080/api/v1/compile
```

## Security model and deployment

- API execution is intentionally not implemented. The API only generates C text in memory; it does not invoke a shell, C compiler, or executable.
- JSON request bodies are capped at 64 KiB and source strings at 60 KiB.
- Read and write timeouts are set to five seconds; idle connection timeout is 30 seconds.
- HTTP worker count is capped at four.
- CORS allows only the exact origin configured in `MINICC_CORS_ORIGIN`; no origin is enabled by default. Credentials are not enabled.
- API error messages do not expose server paths or internal exception details.
- The API listens on `127.0.0.1:8080` by default. For deployment, bind it only as required behind a TLS-terminating reverse proxy, configure the exact portfolio origin, and apply external rate limiting, request/concurrency controls, monitoring, and firewall rules. Do not expose the development listener directly to the public internet without an operational review.
- Compilation is bounded by source and worker limits, but there is no independent CPU deadline for an in-progress compiler operation, authentication, or rate limiter. Do not treat these controls as a complete denial-of-service defense.
- The CLI's default mode can execute generated binaries; that behavior is separate from the API executable. Do not expose the CLI as a request handler.

## Deployment requirements

Build `minicc-api` for the target server and run it as a supervised service. Set `MINICC_HOST`, `MINICC_PORT`, and `MINICC_CORS_ORIGIN` in the deployment environment. Proxy HTTPS requests to the local service, set the GitHub Pages frontend's API base URL at its own build/deployment time, and keep frontend/backend origins aligned with the CORS setting. GitHub Pages hosts static assets only; it does not host this C++ process.

## Limitations

- No remote execution or runtime output is provided.
- The API currently has no authentication, rate limiting, or per-request CPU deadline.
- The compiler reports the first parser error per request; lexical and semantic diagnostics can contain multiple errors.
- Responses return the AST and IR as readable text, not structured node/instruction objects.
- Output size is bounded indirectly by the source limit, not by a separate serialized-response cap.
