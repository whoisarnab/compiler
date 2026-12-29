# MiniCC Portfolio Playground

A standalone HTML/CSS/vanilla JavaScript page for the MiniCC C++ compiler API. All compiler results are returned by the backend; the page does not simulate output or execute code.

## Local testing

From the repository root, build the API:

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Start the API in one terminal. The allowed CORS origin must match the page's origin:

```sh
MINICC_HOST=127.0.0.1 MINICC_PORT=8080 \
MINICC_CORS_ORIGIN=http://127.0.0.1:5173 ./build/minicc-api
```

Serve the repository root in another terminal (Python's standard library only):

```sh
python3 -m http.server 5173 --directory .
```

Open `http://127.0.0.1:5173/minicc/`. The local API origin is set in `config.js` to `http://127.0.0.1:8080`. No local development server or build step is needed by the frontend itself; the static server is only required for browser HTTP/CORS behavior.

## Deploy to the portfolio

The compiler workspace is the `whoisarnab/compiler` repository; the portfolio source is a separate `whoisarnab/whoisarnab.github.io` repository. Copy this entire `minicc/` directory into the portfolio repository root:

```text
whoisarnab.github.io/
├── index.html        # existing homepage; leave unchanged
├── styles.css        # existing assets; leave unchanged
├── script.js         # existing assets; leave unchanged
└── minicc/
    ├── index.html
    ├── style.css
    ├── script.js
    └── config.js
```

In the copied `minicc/config.js`, replace the development API origin with the deployed API origin:

```js
window.MINICC_CONFIG = {
  apiBaseUrl: "https://YOUR_API_HOST"
};
```

Set the backend's `MINICC_CORS_ORIGIN` to exactly `https://whoisarnab.github.io`, then publish the new `minicc/` directory through the portfolio repository's existing GitHub Pages workflow/settings. The page URL will be `https://whoisarnab.github.io/minicc/`. No homepage changes are required for that URL to work; add a homepage project link separately if desired.

The page uses relative paths for its local CSS, JavaScript, and config assets, so it works from the Pages subdirectory. It uses the real `/api/v1/health`, `/api/v1/version`, and `/api/v1/compile` endpoints. Generated C is available for inspection only; execution is not supported.
