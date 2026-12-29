(() => {
  "use strict";

  const config = window.MINICC_CONFIG || {};
  const apiBaseUrl = String(config.apiBaseUrl || window.location.origin).replace(/\/+$/, "");
  const apiRoot = `${apiBaseUrl}/api/v1`;
  const editor = document.querySelector("#source-editor");
  const highlighter = document.querySelector("#highlighted-source");
  const lineNumbers = document.querySelector("#line-numbers");
  const compileButton = document.querySelector("#compile-button");
  const resetButton = document.querySelector("#reset-button");
  const loadExampleButton = document.querySelector("#load-example");
  const exampleSelect = document.querySelector("#example-select");
  const compileStatus = document.querySelector("#compile-status");
  const compileStatusLabel = document.querySelector("#compile-status-label");
  const apiStatus = document.querySelector("#api-status");
  const apiStatusLabel = document.querySelector("#api-status-label");
  const announcer = document.querySelector("#live-announcer");
  const tabs = [...document.querySelectorAll(".result-tab")];
  const panels = [...document.querySelectorAll(".result-panel")];

  const examples = {
    hello: `let message: string = "Hello, MiniLang!";
print(message);`,
    arithmetic: `let x: int = 10;
let y: int = 20;
let result: int = x + y * 2;
print(result);`,
    conditions: `let score: int = 85;

if (score >= 80) {
    print("Passed");
} else {
    print("Try again");
}`,
    loops: `let i: int = 1;

while (i <= 5) {
    print(i);
    i = i + 1;
}`,
    functions: `fn add(a: int, b: int): int {
    return a + b;
}

let result: int = add(10, 32);
print(result);`
  };

  const tokenPattern = /"(?:\\.|[^"\\])*"?|[A-Za-z_]\w*|\d+(?:\.\d+)?|&&|\|\||==|!=|<=|>=|[+\-*/%=!<>]|[{}()[\];,:]/g;
  const keywords = new Set(["let", "const", "fn", "if", "else", "while", "return", "print"]);
  const types = new Set(["int", "float", "bool", "string", "void"]);
  const booleans = new Set(["true", "false"]);
  const punctuators = new Set(["{", "}", "(", ")", "[", "]", ";", ":", ","]);
  const operators = new Set(["+", "-", "*", "/", "%", "=", "!", "==", "!=", "<", "<=", ">", ">=", "&&", "||"]);

  function escapeHtml(value) {
    return value.replace(/[&<>"']/g, character => ({
      "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
    })[character]);
  }

  function renderHighlightedSource() {
    const source = editor.value;
    let output = "";
    let offset = 0;
    tokenPattern.lastIndex = 0;
    for (const match of source.matchAll(tokenPattern)) {
      const token = match[0];
      const index = match.index;
      output += escapeHtml(source.slice(offset, index));
      let tokenClass = "syntax-identifier";
      if (token.startsWith('"')) tokenClass = "syntax-string";
      else if (keywords.has(token)) tokenClass = "syntax-keyword";
      else if (types.has(token)) tokenClass = "syntax-type";
      else if (booleans.has(token)) tokenClass = "syntax-boolean";
      else if (/^\d/.test(token)) tokenClass = "syntax-number";
      else if (operators.has(token)) tokenClass = "syntax-operator";
      else if (punctuators.has(token)) tokenClass = "syntax-punctuation";
      else if (/^\s*\(/.test(source.slice(index + token.length))) tokenClass = "syntax-function";
      output += `<span class="${tokenClass}">${escapeHtml(token)}</span>`;
      offset = index + token.length;
    }
    output += escapeHtml(source.slice(offset));
    highlighter.innerHTML = `${output}${source.endsWith("\n") ? " " : "\n"}`;

    const count = source.split("\n").length;
    lineNumbers.textContent = Array.from({ length: count }, (_, index) => index + 1).join("\n");
    document.querySelector("#character-count").textContent = `${source.length.toLocaleString()} chars`;
  }

  function syncEditorScroll() {
    highlighter.parentElement.scrollTop = editor.scrollTop;
    highlighter.parentElement.scrollLeft = editor.scrollLeft;
    lineNumbers.scrollTop = editor.scrollTop;
  }

  function setApiStatus(state, message) {
    apiStatus.dataset.state = state;
    apiStatusLabel.textContent = message;
  }

  function setCompileStatus(state, message) {
    compileStatus.dataset.state = state;
    compileStatusLabel.textContent = message;
    announcer.textContent = message;
  }

  function clearResultViews() {
    const output = document.querySelector("#output-content");
    output.replaceChildren();
    const emptyState = document.createElement("div");
    emptyState.className = "empty-state";
    const glyph = document.createElement("span");
    glyph.className = "empty-glyph";
    glyph.setAttribute("aria-hidden", "true");
    glyph.textContent = "↳";
    const heading = document.createElement("strong");
    heading.textContent = "Your compiler report will appear here";
    const description = document.createElement("p");
    description.textContent = "Compile source to see diagnostics and the actual result returned by MiniCC.";
    emptyState.append(glyph, heading, description);
    output.append(emptyState);

    const placeholders = {
      "tokens-content": "Compile a program to inspect its tokens.",
      "ast-content": "Compile a program to inspect its AST.",
      "semantic-content": "Compile a program to inspect semantic analysis.",
      "ir-content": "Compile a program to inspect its IR.",
      "c-content": "Compile a valid program to inspect generated C."
    };
    for (const [id, message] of Object.entries(placeholders)) {
      const element = document.querySelector(`#${id}`);
      element.textContent = message;
      element.classList.add("empty-output");
    }
  }

  function showError(message, statusText = "Request failed") {
    clearResultViews();
    const output = document.querySelector("#output-content");
    output.replaceChildren();
    const card = document.createElement("div");
    card.className = "report-card report-error";
    const heading = document.createElement("strong");
    heading.textContent = statusText;
    const detail = document.createElement("p");
    detail.textContent = message;
    card.append(heading, detail);
    output.append(card);
    setCompileStatus("error", statusText);
    selectTab("output");
  }

  function jsonText(value) {
    return JSON.stringify(value, null, 2);
  }

  function renderOutput(result) {
    const output = document.querySelector("#output-content");
    output.replaceChildren();

    const card = document.createElement("div");
    card.className = `report-card ${result.success ? "report-success" : "report-error"}`;
    const heading = document.createElement("strong");
    heading.textContent = result.success ? "Compilation succeeded" : "Compilation failed";
    const description = document.createElement("p");
    description.textContent = result.success
      ? "MiniCC generated C code. The playground does not execute programs."
      : "MiniCC returned diagnostics for this source.";
    card.append(heading, description);
    output.append(card);

    const diagnostics = Array.isArray(result.diagnostics) ? result.diagnostics : [];
    const sectionTitle = document.createElement("div");
    sectionTitle.className = "diagnostics-heading";
    sectionTitle.textContent = diagnostics.length ? "Diagnostics" : "Diagnostics · none";
    output.append(sectionTitle);

    if (diagnostics.length === 0) {
      const empty = document.createElement("p");
      empty.className = "diagnostics-empty";
      empty.textContent = "No diagnostics were reported by MiniCC.";
      output.append(empty);
      return;
    }

    const list = document.createElement("ul");
    list.className = "diagnostic-list";
    for (const diagnostic of diagnostics) {
      const item = document.createElement("li");
      const location = document.createElement("span");
      location.className = "diagnostic-location";
      location.textContent = `Line ${diagnostic.line ?? "?"}, column ${diagnostic.column ?? "?"}`;
      const message = document.createElement("span");
      message.className = "diagnostic-message";
      message.textContent = diagnostic.message || "Compiler diagnostic";
      item.append(location, message);
      list.append(item);
    }
    output.append(list);
  }

  function renderCompilation(result) {
    renderOutput(result);
    document.querySelector("#tokens-content").textContent = jsonText(result.tokens ?? []);
    document.querySelector("#tokens-content").classList.remove("empty-output");
    document.querySelector("#ast-content").textContent = result.ast ?? "No AST was returned because parsing did not complete.";
    document.querySelector("#ast-content").classList.toggle("empty-output", result.ast == null);
    document.querySelector("#semantic-content").textContent = jsonText(result.semantic ?? null);
    document.querySelector("#semantic-content").classList.remove("empty-output");
    document.querySelector("#ir-content").textContent = result.ir ?? "IR was not produced because parsing did not complete.";
    document.querySelector("#ir-content").classList.toggle("empty-output", result.ir == null);
    document.querySelector("#c-content").textContent = result.generated_c ?? "No C code was generated for this source.";
    document.querySelector("#c-content").classList.toggle("empty-output", result.generated_c == null);

    const version = result.compiler_version;
    if (typeof version === "string") {
      document.querySelector("#compiler-version").textContent = `MiniCC ${version}`;
    }
    if (typeof result.language_version === "string") {
      document.querySelector("#language-version").textContent = `v${result.language_version}`;
    }
    if (result.success) {
      setCompileStatus("success", "Compilation succeeded");
    } else {
      setCompileStatus("error", "Compilation failed");
    }
  }

  function selectTab(name) {
    for (const tab of tabs) {
      const active = tab.dataset.tab === name;
      tab.classList.toggle("is-active", active);
      tab.setAttribute("aria-selected", String(active));
      tab.tabIndex = active ? 0 : -1;
    }
    for (const panel of panels) panel.hidden = panel.id !== `panel-${name}`;
  }

  async function readJsonResponse(response) {
    let body;
    try {
      body = await response.json();
    } catch {
      throw new Error(`The API returned an unreadable response (HTTP ${response.status}).`);
    }
    if (!response.ok) {
      throw new Error(body?.error?.message || `The API request failed (HTTP ${response.status}).`);
    }
    return body;
  }

  async function checkApi() {
    const controller = new AbortController();
    const timeout = window.setTimeout(() => controller.abort(), 5000);
    try {
      const response = await fetch(`${apiRoot}/version`, { signal: controller.signal });
      const version = await readJsonResponse(response);
      document.querySelector("#compiler-version").textContent = `MiniCC ${version.compiler_version}`;
      document.querySelector("#language-version").textContent = `v${version.language_version}`;
      setApiStatus("online", "Compiler API online");
    } catch {
      setApiStatus("offline", "Compiler API unavailable");
    } finally {
      window.clearTimeout(timeout);
    }
  }

  async function compileSource() {
    const controller = new AbortController();
    const timeout = window.setTimeout(() => controller.abort(), 20000);
    compileButton.disabled = true;
    resetButton.disabled = true;
    loadExampleButton.disabled = true;
    exampleSelect.disabled = true;
    editor.disabled = true;
    compileButton.classList.add("is-loading");
    setCompileStatus("working", "Compiling with MiniCC");
    selectTab("output");

    try {
      const response = await fetch(`${apiRoot}/compile`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ source: editor.value }),
        signal: controller.signal
      });
      const result = await readJsonResponse(response);
      if (!result || typeof result.success !== "boolean" ||
          !Array.isArray(result.diagnostics)) {
        throw new Error("The API response did not match the documented MiniCC result format.");
      }
      renderCompilation(result);
      setApiStatus("online", "Compiler API online");
    } catch (error) {
      const timedOut = error.name === "AbortError";
      const message = timedOut
        ? "The request timed out. Check the API service and try again."
        : error instanceof TypeError
          ? "Could not reach the API. Check that it is running and that its origin is configured for this site."
          : error.message || "The compiler API request failed.";
      setApiStatus("offline", "Compiler API unavailable");
      showError(message, timedOut ? "Request timed out" : "Compiler API error");
    } finally {
      window.clearTimeout(timeout);
      compileButton.disabled = false;
      resetButton.disabled = false;
      loadExampleButton.disabled = false;
      exampleSelect.disabled = false;
      editor.disabled = false;
      compileButton.classList.remove("is-loading");
    }
  }

  editor.addEventListener("input", () => {
    renderHighlightedSource();
    clearResultViews();
    setCompileStatus("idle", "Source changed · compile to refresh");
  });
  editor.addEventListener("scroll", syncEditorScroll);
  editor.addEventListener("keydown", event => {
    if (event.key === "Tab") {
      event.preventDefault();
      const start = editor.selectionStart;
      const end = editor.selectionEnd;
      editor.setRangeText("  ", start, end, "end");
      editor.dispatchEvent(new Event("input", { bubbles: true }));
    }
    if (event.key === "Enter" && (event.metaKey || event.ctrlKey)) {
      event.preventDefault();
      compileSource();
    }
  });

  compileButton.addEventListener("click", compileSource);
  resetButton.addEventListener("click", () => {
    editor.value = "";
    exampleSelect.value = "";
    loadExampleButton.classList.remove("has-selection");
    renderHighlightedSource();
    clearResultViews();
    setCompileStatus("idle", "Ready to compile");
    selectTab("output");
    editor.focus();
  });
  loadExampleButton.addEventListener("click", () => {
    const example = examples[exampleSelect.value];
    if (!example) {
      exampleSelect.focus();
      return;
    }
    editor.value = example;
    renderHighlightedSource();
    clearResultViews();
    setCompileStatus("idle", "Example loaded · ready to compile");
    editor.focus();
  });
  exampleSelect.addEventListener("change", () => {
    loadExampleButton.classList.toggle("has-selection", Boolean(exampleSelect.value));
  });

  tabs.forEach((tab, index) => {
    tab.addEventListener("click", () => selectTab(tab.dataset.tab));
    tab.addEventListener("keydown", event => {
      if (event.key !== "ArrowLeft" && event.key !== "ArrowRight") return;
      event.preventDefault();
      const direction = event.key === "ArrowRight" ? 1 : -1;
      const next = tabs[(index + direction + tabs.length) % tabs.length];
      selectTab(next.dataset.tab);
      next.focus();
    });
  });

  renderHighlightedSource();
  selectTab("output");
  checkApi();
})();
