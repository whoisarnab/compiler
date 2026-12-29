# MiniCC Playground

Static HTML, CSS, and vanilla JavaScript frontend for the MiniCC HTTP API. It uses the documented `POST /api/v1/compile` response directly; the browser never fabricates compiler results or executes programs.

## Local development

1. Build MiniCC and its API from the repository root:

   ```sh
   cmake -S . -B build
   cmake --build build -j
   ```

2. In `config.js`, set `apiBaseUrl` to the local API origin (default: `http://127.0.0.1:8080`).
3. Start the API with an origin matching the static server:

   ```sh
   MINICC_HOST=127.0.0.1 MINICC_PORT=8080 \
   MINICC_CORS_ORIGIN=http://127.0.0.1:5173 ./build/minicc-api
   ```

4. In a second terminal, serve the repository's `web/` directory:

   ```sh
   python3 -m http.server 5173 --directory web
   ```

5. Open `http://127.0.0.1:5173`.

No frontend package installation or build step is required.

## Deployment

Deploy `web/` as static assets (for example, GitHub Pages) and deploy `minicc-api` as a separate C++ service behind HTTPS. At deployment time, update `config.js` with the API origin:

```js
window.MINICC_CONFIG = {
  apiBaseUrl: "https://your-api-host.example"
};
```

The shown domain is a placeholder; replace it with the deployed API origin. Set the API's `MINICC_CORS_ORIGIN` to the exact GitHub Pages origin. Do not enable program execution or expose internal service details.

## Interface behavior

- Load one of the sample MiniLang sources into the editor, then compile against the API.
- Result tabs show the returned diagnostics, token JSON, AST text, semantic result, IR text, and generated C.
- Editor highlighting is presentation-only; all displayed compiler data comes from MiniCC's API.
- `Ctrl+Enter` / `⌘+Enter` compiles. Reset clears the editor and result views.
- The frontend never sends `execute` and does not offer execution.
