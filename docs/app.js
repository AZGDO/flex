/* ============================================================================
 * flex — Interactive Benchmark, Accuracy & DAG Client (zero dependencies)
 * ============================================================================ */
(() => {
  "use strict";

  const DATA = JSON.parse(document.getElementById("bench-data").textContent);

  const state = {
    view: "1t",          // 1t | 10t | rss | inproc
    filter: "all",       // all | sqlite | lua | big
    scale: "log",        // log | linear
    showFd: false,       // fast-decomp comparison hidden by default
    sortCol: "flex",
    sortDir: "desc",
    customExternal: null,
  };

  // Restore theme early-safe (?theme=light|dark overrides for shareable links)
  const root = document.documentElement;
  const initParams = new URLSearchParams(window.location.search);
  const savedTheme = (() => {
    try { return localStorage.getItem("flex-theme"); } catch { return null; }
  })();
  const urlTheme = initParams.get("theme");
  if (urlTheme === "light" || urlTheme === "dark") {
    root.setAttribute("data-theme", urlTheme);
  } else if (savedTheme === "light" || savedTheme === "dark") {
    root.setAttribute("data-theme", savedTheme);
  } else {
    root.setAttribute("data-theme", "dark");
  }

  // Restore URL query params
  const params = new URLSearchParams(window.location.search);
  if (["1t", "10t", "rss", "inproc"].includes(params.get("view"))) {
    state.view = params.get("view");
  }
  if (["all", "sqlite", "lua", "big"].includes(params.get("filter"))) {
    state.filter = params.get("filter");
  }
  if (["log", "linear"].includes(params.get("scale"))) {
    state.scale = params.get("scale");
  }

  function syncUrl() {
    try {
      const u = new URL(window.location.href);
      u.searchParams.set("view", state.view);
      u.searchParams.set("filter", state.filter);
      u.searchParams.set("scale", state.scale);
      window.history.replaceState(null, "", u.toString());
    } catch { /* file:// safe */ }
  }

  // Theme toggle
  const themeBtn = document.getElementById("theme-toggle");
  const themeLabel = document.getElementById("theme-label");
  function updateThemeBtn() {
    const isLight = root.getAttribute("data-theme") === "light";
    if (themeLabel) themeLabel.textContent = isLight ? "Dark" : "Light";
    if (themeBtn) themeBtn.setAttribute("aria-label", isLight ? "Switch to dark mode" : "Switch to light mode");
    const meta = document.querySelector('meta[name="theme-color"]');
    if (meta) meta.setAttribute("content", isLight ? "#f3f4f6" : "#0d0f13");
  }
  updateThemeBtn();
  if (themeBtn) {
    themeBtn.addEventListener("click", () => {
      const next = root.getAttribute("data-theme") === "light" ? "dark" : "light";
      root.setAttribute("data-theme", next);
      try { localStorage.setItem("flex-theme", next); } catch { /* ignore */ }
      updateThemeBtn();
    });
  }

  // Mobile drawer
  const menuBtn = document.getElementById("menu-toggle");
  const drawer = document.getElementById("mobile-drawer");
  const scrim = document.getElementById("drawer-scrim");
  function setDrawer(open) {
    drawer.classList.toggle("open", open);
    scrim.classList.toggle("open", open);
    menuBtn.setAttribute("aria-expanded", String(open));
    if (open) drawer.querySelector("a, button")?.focus();
  }
  if (menuBtn && drawer && scrim) {
    menuBtn.addEventListener("click", () => setDrawer(!drawer.classList.contains("open")));
    scrim.addEventListener("click", () => setDrawer(false));
    drawer.querySelectorAll("a").forEach((a) => a.addEventListener("click", () => setDrawer(false)));
    document.addEventListener("keydown", (e) => {
      if (e.key === "Escape" && drawer.classList.contains("open")) setDrawer(false);
    });
  }

  // Interactive cursor-reactive key light + subtle parallax over real transparent blades
  const bladeStage = document.getElementById("blade-stage");
  if (bladeStage && !window.matchMedia("(prefers-reduced-motion: reduce)").matches) {
    bladeStage.addEventListener("pointermove", (e) => {
      const r = bladeStage.getBoundingClientRect();
      const nx = (e.clientX - r.left) / r.width;
      const ny = (e.clientY - r.top) / r.height;
      const px = Math.max(0, Math.min(100, nx * 100));
      const py = Math.max(0, Math.min(100, ny * 100));
      bladeStage.style.setProperty("--lx", px.toFixed(1) + "%");
      bladeStage.style.setProperty("--ly", py.toFixed(1) + "%");
      bladeStage.style.setProperty("--px", ((nx - 0.5) * 14).toFixed(1) + "px");
      bladeStage.style.setProperty("--py", ((ny - 0.5) * 8).toFixed(1) + "px");
    });
    bladeStage.addEventListener("pointerleave", () => {
      bladeStage.style.setProperty("--lx", "50%");
      bladeStage.style.setProperty("--ly", "44%");
      bladeStage.style.setProperty("--px", "0px");
      bladeStage.style.setProperty("--py", "0px");
    });
  }

  // Formatters
  function fmtTime(ms) {
    if (ms == null) return "—";
    if (ms >= 60000) return (ms / 60000).toFixed(1) + " min";
    if (ms >= 1000) return (ms / 1000).toFixed(2) + " s";
    return ms.toFixed(1) + " ms";
  }

  function fmtRss(mb) {
    if (mb == null) return "—";
    if (mb >= 1024) return (mb / 1024).toFixed(2) + " GB";
    return Math.round(mb) + " MB";
  }

  function fmtSpeedup(other, flex) {
    if (other == null || flex == null || flex <= 0) return "—";
    const r = other / flex;
    if (r >= 100) return Math.round(r) + "×";
    return r.toFixed(2) + "×";
  }

  function matchesFilter(row) {
    if (state.filter === "all") return true;
    if (state.filter === "sqlite") return row.name.startsWith("sqlite");
    if (state.filter === "lua") return row.name.startsWith("lua");
    if (state.filter === "big") return row.name.startsWith("big-");
    return true;
  }

  function getActiveRows() {
    const src = state.view === "inproc" ? DATA.inproc : DATA.exports;
    let rows = src.filter(matchesFilter).map((r) => {
      let flexVal, fdVal = null, idaVal = null, ghidraVal = null, isMemory = false;
      if (state.view === "1t") {
        flexVal = r.flex_1t_ms;
        if (state.showFd) fdVal = r.fd_1t_ms;
        idaVal = r.ida_wall_ms ?? null;
        ghidraVal = r.ghidra_pub_ms ?? null;
      } else if (state.view === "10t") {
        flexVal = r.flex_10t_ms;
        if (state.showFd) fdVal = r.fd_10t_ms;
        idaVal = r.ida_wall_ms ?? null;
        ghidraVal = r.ghidra_pub_ms ?? null;
      } else if (state.view === "rss") {
        flexVal = r.flex_rss_mb;
        if (state.showFd) fdVal = r.fd_rss_mb;
        isMemory = true;
        idaVal = r.ida_rss_mb ?? null;
        ghidraVal = r.ghidra_pub_rss_mb ?? null;
      } else {
        flexVal = r.flex_total_10t_ms;
        if (state.showFd) fdVal = r.fd_total_10t_ms;
        idaVal = r.ida_wall_ms ?? null;
        ghidraVal = r.ghidra_pub_ms ?? null;
      }

      if (state.customExternal && state.customExternal[r.name]) {
        const ce = state.customExternal[r.name];
        if (!isMemory && typeof ce.ida_ms === "number") idaVal = ce.ida_ms;
        if (!isMemory && typeof ce.ghidra_ms === "number") ghidraVal = ce.ghidra_ms;
        if (isMemory && typeof ce.ida_rss_mb === "number") idaVal = ce.ida_rss_mb;
        if (isMemory && typeof ce.ghidra_rss_mb === "number") ghidraVal = ce.ghidra_rss_mb;
      }

      const refVal = idaVal ?? ghidraVal ?? fdVal;
      const refKind = idaVal != null ? "IDA" : (ghidraVal != null ? "Ghidra*" : (fdVal != null ? "fd" : null));

      return {
        ...r,
        flexVal,
        fdVal,
        idaVal,
        ghidraVal,
        refVal,
        refKind,
        ratio: flexVal > 0 && fdVal != null ? fdVal / flexVal : 0,
        isMemory,
      };
    });

    rows.sort((a, b) => {
      let av, bv;
      switch (state.sortCol) {
        case "name": av = a.name; bv = b.name; break;
        case "funcs": av = a.funcs || 0; bv = b.funcs || 0; break;
        case "flex": av = a.flexVal ?? -1; bv = b.flexVal ?? -1; break;
        case "fd": av = a.fdVal ?? -1; bv = b.fdVal ?? -1; break;
        case "ida": av = a.idaVal ?? -1; bv = b.idaVal ?? -1; break;
        case "ghidra": av = a.ghidraVal ?? -1; bv = b.ghidraVal ?? -1; break;
        case "ratio": av = a.ratio; bv = b.ratio; break;
        default: av = a.flexVal ?? -1; bv = b.flexVal ?? -1;
      }
      if (av < bv) return state.sortDir === "asc" ? -1 : 1;
      if (av > bv) return state.sortDir === "asc" ? 1 : -1;
      return 0;
    });
    return rows;
  }

  function scaleFrac(val, maxVal, minVal) {
    if (val == null || val <= 0 || maxVal <= 0) return 0;
    if (state.scale === "linear") {
      return Math.max(0.012, Math.min(1, val / maxVal));
    }
    const lo = Math.log10(Math.max(1, minVal * 0.5));
    const hi = Math.log10(Math.max(lo + 0.5, maxVal * 1.15));
    return Math.max(0.025, Math.min(1, (Math.log10(Math.max(1, val)) - lo) / (hi - lo)));
  }

  function escapeHtml(s) {
    return String(s).replace(/[&<>"']/g, (c) => ({
      "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;",
    }[c]));
  }

  const chartEl = document.getElementById("bench-chart");
  const tbodyEl = document.getElementById("bench-tbody");
  const noteEl = document.getElementById("bench-note");
  const colFlexEl = document.getElementById("col-flex");
  const colFdEl = document.getElementById("col-fd");
  const colRatioEl = document.getElementById("col-ratio");

  function renderBench() {
    // Sync pressed states
    document.querySelectorAll("[data-view]").forEach((b) => {
      b.setAttribute("aria-pressed", String(b.dataset.view === state.view));
    });
    document.querySelectorAll("[data-filter]").forEach((b) => {
      b.setAttribute("aria-pressed", String(b.dataset.filter === state.filter));
    });
    const scaleBtn = document.getElementById("scale-toggle");
    if (scaleBtn) {
      scaleBtn.setAttribute("aria-pressed", String(state.scale === "log"));
      scaleBtn.textContent = state.scale === "log" ? "Scale: Log" : "Scale: Linear";
    }
    const fdBtn = document.getElementById("fd-toggle");
    if (fdBtn) {
      fdBtn.setAttribute("aria-pressed", String(state.showFd));
      fdBtn.textContent = state.showFd ? "fast-decomp: Shown" : "fast-decomp: Hidden";
    }
    document.querySelectorAll(".fd-only").forEach((el) => {
      el.hidden = !state.showFd;
    });

    const isMemory = state.view === "rss";
    const fmt = isMemory ? fmtRss : fmtTime;
    if (colFlexEl) colFlexEl.textContent = isMemory ? "flex RSS" : "flex";
    if (colFdEl) colFdEl.textContent = isMemory ? "fd RSS" : "fast-decomp";
    if (colRatioEl) colRatioEl.textContent = isMemory ? "RAM ratio" : "vs fd";

    if (noteEl) {
      if (state.view === "1t") {
        noteEl.innerHTML = '<strong>1-thread export (--jobs 1):</strong> decompiles Lua ELF in <strong>126 ms</strong> (162× faster than IDA Pro 9.4), SQLite ELF in <strong>400 ms</strong> (330× faster), and <code>big-elf-musl</code> (35,941 fn) in <strong>5.78 s</strong>.';
      } else if (state.view === "10t") {
        noteEl.innerHTML = '<strong>10-thread export (--jobs 10):</strong> <code>flex</code> hits <strong>82×–700×</strong> over IDA Pro 9.4 (M1 Max) and <strong>398×–1,362×</strong> over published Ghidra 12.2 baselines. Honest caveat: 10T scaling is <strong>1.61×</strong> due to coarse PoolTasks/write spikes on <code>big-elf-musl</code> (4.68 s export vs 1.23 s in-process).';
      } else if (state.view === "rss") {
        noteEl.innerHTML = '<strong>Peak RSS:</strong> uses <strong>5.9×–11.9× less memory</strong> than IDA Pro 9.4 on measured runs and <strong>21×–63× less</strong> than published Ghidra 12.2 baselines (SQLite ELF 91 MB vs 540 MB IDA / 1.9 GB Ghidra).';
      } else {
        noteEl.innerHTML = '<strong>In-process null-sink (10T, no file write):</strong> isolates decompilation speed — <code>m-musl-O2</code> <strong>8.0 ms</strong>, <code>lua-musl-O2</code> <strong>62.3 ms</strong>, <code>sqlite-musl-O2</code> <strong>168.3 ms</strong>, <code>big-elf-musl</code> <strong>1.23 s</strong> (functions stage 799.5 ms).';
      }
    }

    const rows = getActiveRows();
    if (!rows.length) {
      chartEl.innerHTML = '<div class="empty-row">No fixtures match this filter. <button type="button" class="pill-btn" id="reset-filters">Reset filters</button></div>';
      tbodyEl.innerHTML = "";
      const reset = document.getElementById("reset-filters");
      if (reset) reset.addEventListener("click", () => { state.filter = "all"; syncUrl(); renderBench(); });
      return;
    }

    let maxVal = 0;
    let minVal = Infinity;
    for (const r of rows) {
      for (const v of [r.flexVal, r.fdVal, r.idaVal, r.ghidraVal]) {
        if (v != null && v > 0) {
          if (v > maxVal) maxVal = v;
          if (v < minVal) minVal = v;
        }
      }
    }

    const barHtml = (cls, val, label) => {
      if (val == null || val <= 0) return "";
      const f = scaleFrac(val, maxVal, minVal);
      return `<div class="bar-line" title="${escapeHtml(label)}: ${escapeHtml(fmt(val))}">
        <div class="bar-track"><div class="bar-fill ${cls}" style="transform:scaleX(${f.toFixed(4)})"></div></div>
        <span class="bar-val${cls === "flex" ? " is-flex" : ""}">${escapeHtml(fmt(val))}</span>
      </div>`;
    };

    chartEl.innerHTML = rows.map((r) => {
      let ratioClass = "ratio-mid";
      let ratioText = "—";
      if (state.showFd && r.fdVal != null) {
        ratioClass = r.ratio >= 1.0 ? "ratio-win" : (r.ratio >= 0.85 ? "ratio-mid" : "ratio-slow");
        ratioText = isMemory
          ? (r.fdVal / r.flexVal).toFixed(2) + "× less"
          : fmtSpeedup(r.fdVal, r.flexVal) + " fd";
      } else if (r.idaVal != null) {
        ratioClass = "ratio-win";
        ratioText = isMemory
          ? (r.idaVal / r.flexVal).toFixed(1) + "× less"
          : fmtSpeedup(r.idaVal, r.flexVal) + " IDA";
      } else if (r.ghidraVal != null) {
        ratioClass = "ratio-win";
        ratioText = isMemory
          ? (r.ghidraVal / r.flexVal).toFixed(0) + "× less"
          : fmtSpeedup(r.ghidraVal, r.flexVal) + " Gh*";
      }
      const subParts = [];
      if (r.funcs) subParts.push(r.funcs.toLocaleString() + " fn");
      if (r.fmt) subParts.push(r.fmt);
      const idaNote = state.showFd && r.idaVal ? ` · IDA ${fmtSpeedup(r.idaVal, r.flexVal)}` : "";
      return `<div class="chart-row">
        <div class="chart-fixture">
          <div class="chart-fixture-name">${escapeHtml(r.name)}</div>
          <div class="chart-fixture-sub">${escapeHtml(subParts.join(" · ") + idaNote)}</div>
        </div>
        <div class="bar-stack">
          ${barHtml("flex", r.flexVal, "flex")}
          ${barHtml("ida", r.idaVal, "IDA Pro 9.4 (M1 Max)")}
          ${barHtml("ghidra", r.ghidraVal, "Ghidra 12.2 (Linux 6c ref)")}
          ${state.showFd ? barHtml("fd", r.fdVal, "fast-decomp") : ""}
        </div>
        <div class="chart-ratio ${ratioClass}">${escapeHtml(ratioText)}</div>
      </div>`;
    }).join("");

    tbodyEl.innerHTML = rows.map((r) => {
      const ratioClass = r.ratio >= 1.0 ? "ratio-win" : (r.ratio >= 0.85 ? "ratio-mid" : "ratio-slow");
      const idaCell = r.idaVal != null ? `${fmt(r.idaVal)} <span style="color:var(--ink-muted)">(${fmtSpeedup(r.idaVal, r.flexVal)})</span>` : "—";
      const ghidraCell = r.ghidraVal != null ? `${fmt(r.ghidraVal)} <span style="color:var(--ink-muted)">(${fmtSpeedup(r.ghidraVal, r.flexVal)})</span>` : "—";
      const fdCols = state.showFd
        ? `<td class="num">${escapeHtml(fmt(r.fdVal))}</td><td class="num ${ratioClass}">${escapeHtml(fmtSpeedup(r.fdVal, r.flexVal))}</td>`
        : "";
      return `<tr>
        <td class="name-cell">${escapeHtml(r.name)}</td>
        <td class="num">${r.funcs ? r.funcs.toLocaleString() : "—"}</td>
        <td class="num" style="color:var(--ink-primary);font-weight:500">${escapeHtml(fmt(r.flexVal))}</td>
        ${fdCols}
        <td class="num">${idaCell}</td>
        <td class="num">${ghidraCell}</td>
      </tr>`;
    }).join("");
  }

  // Controls
  document.querySelectorAll("[data-view]").forEach((btn) => {
    btn.addEventListener("click", () => {
      state.view = btn.dataset.view;
      syncUrl();
      renderBench();
    });
  });
  document.querySelectorAll("[data-filter]").forEach((btn) => {
    btn.addEventListener("click", () => {
      state.filter = btn.dataset.filter;
      syncUrl();
      renderBench();
    });
  });
  const scaleBtn = document.getElementById("scale-toggle");
  if (scaleBtn) {
    scaleBtn.addEventListener("click", () => {
      state.scale = state.scale === "log" ? "linear" : "log";
      syncUrl();
      renderBench();
    });
  }
  const fdBtn = document.getElementById("fd-toggle");
  if (fdBtn) {
    fdBtn.addEventListener("click", () => {
      state.showFd = !state.showFd;
      if (!state.showFd && (state.sortCol === "fd" || state.sortCol === "ratio")) {
        state.sortCol = "flex";
      }
      renderBench();
    });
  }

  document.querySelectorAll(".sort-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      const col = btn.dataset.sort;
      if (state.sortCol === col) {
        state.sortDir = state.sortDir === "desc" ? "asc" : "desc";
      } else {
        state.sortCol = col;
        state.sortDir = col === "name" ? "asc" : "desc";
      }
      renderBench();
    });
  });

  // Client-side custom JSON overlay
  const jsonToggle = document.getElementById("json-toggle");
  const jsonDrawer = document.getElementById("json-drawer");
  const jsonInput = document.getElementById("json-input");
  const jsonApply = document.getElementById("json-apply");
  const jsonError = document.getElementById("json-error");
  if (jsonToggle && jsonDrawer) {
    jsonToggle.addEventListener("click", () => {
      const open = jsonDrawer.classList.toggle("open");
      jsonToggle.setAttribute("aria-expanded", String(open));
      if (open) jsonInput?.focus();
    });
  }
  if (jsonApply && jsonInput && jsonError) {
    jsonApply.addEventListener("click", () => {
      jsonError.textContent = "";
      const raw = jsonInput.value.trim();
      if (!raw) {
        state.customExternal = null;
        renderBench();
        return;
      }
      try {
        const parsed = JSON.parse(raw);
        if (typeof parsed !== "object" || parsed === null || Array.isArray(parsed)) {
          throw new Error('Expected object keyed by fixture name, e.g. {"sqlite-musl-O2": {"ida_ms": 42000}}');
        }
        state.customExternal = parsed;
        renderBench();
      } catch (err) {
        jsonError.textContent = "Invalid JSON: " + err.message;
      }
    });
  }

  // Accuracy table
  const accBody = document.getElementById("acc-tbody");
  if (accBody) {
    accBody.innerHTML = DATA.accuracy.map((a) => {
      const fnCls = a.fn_status === "exact" ? "badge-ok" : "badge-neutral";
      const fnLabel = a.fn_status === "exact" ? "✓ Exact" : "△ " + a.fn_addr;
      const disCls = a.disasm === "Exact" ? "badge-ok" : (a.disasm === "—" ? "badge-neutral" : "badge-warn");
      const decStr = a.dec_avg != null ? a.dec_avg.toFixed(1) + "%" : "—";
      const callStr = a.dec_calls != null ? a.dec_calls.toFixed(1) + "%" : "—";
      const cfgStr = a.dec_cfg != null ? a.dec_cfg.toFixed(1) + "%" : "—";
      return `<tr>
        <td class="name-cell">${escapeHtml(a.name)}</td>
        <td><span class="badge ${fnCls}">${escapeHtml(fnLabel)}</span></td>
        <td><span class="badge ${disCls}">${escapeHtml(a.disasm)}</span></td>
        <td class="num" style="color:var(--ink-primary);font-weight:500">${decStr}</td>
        <td class="num">${callStr}</td>
        <td class="num">${cfgStr}</td>
      </tr>`;
    }).join("");
  }

  // Interactive Architecture DAG
  const DAG_INFO = {
    core:      "core — zero deps: Arena/BitSet/Worklist, FxHash + U64Map, zero-alloc Bytes formatters, frozen Insn & FuncGraph contracts.",
    image:     "image — zero-copy mmap loader for ELF64 & PE32+ x86-64. 16/16 byte-exact vs fd-image (0 diff lines across 288k+ lines); 0.26 ms on SQLite.",
    x86:       "x86 — flat L1D table-driven decoder replacing iced-x86. 2,204 encodings, 0/0/0/0/0 errors across 8.06M real insns, 17.3 ns/insn bench.",
    ir:        "ir — compact SoA SSA function representation (inst/block/edge/site pools, Summary, reusable Cfg & DomTree).",
    discover:  "discover — parallel PoolTasks function discovery, settle loop, jump tables, noreturn fixpoint. 100% exact on 6 fixtures; 10,980 ms → 426 ms on big-elf.",
    lift:      "lift — direct-SSA lifter (zero GetReg/SetReg), backward flag liveness & fusion, epoch-cleared GVN, jump-table OP_SWITCH.",
    opt:       "opt — @overflow(wrap) folding, dirty-slot stack promotion, single-pass DCE, sound callee Summary generation.",
    structure: "structure — faithful fd-structure port (loops, if/else, switch, verified region tree, flat fallback). 62/62 tests, 0 steady-state allocs, 91 ns/block.",
    emit:      "emit — streaming C emitter straight to reusable std.bytes.Bytes (zero AST), inline depth 12, parallel-copy sequentializer. Foundation for Fear Mode.",
    cli:       "cli — Tarjan SCC + bottom-up wave scheduler, coarse n_buckets parallelism, deterministic 1T==10T output, functions/disasm/decompile/export/bench.",
  };
  const dagNodes = document.querySelectorAll(".dag-node");
  const dagDetail = document.getElementById("dag-detail-text");
  dagNodes.forEach((node) => {
    node.addEventListener("click", () => {
      dagNodes.forEach((n) => n.classList.remove("active"));
      node.classList.add("active");
      if (dagDetail && DAG_INFO[node.dataset.pkg]) {
        dagDetail.textContent = DAG_INFO[node.dataset.pkg];
      }
    });
    node.addEventListener("keydown", (e) => {
      if (e.key === "Enter" || e.key === " ") {
        e.preventDefault();
        node.click();
      }
    });
  });

  // Copy quickstart
  const copyBtn = document.getElementById("copy-quickstart");
  const copyLabel = document.getElementById("copy-label");
  const copyPath = document.getElementById("copy-icon-path");
  const copyLive = document.getElementById("copy-live");
  const QUICKSTART = document.getElementById("quickstart-code")?.textContent || "";
  if (copyBtn) {
    copyBtn.addEventListener("click", async () => {
      try {
        await navigator.clipboard.writeText(QUICKSTART.trim());
      } catch {
        const ta = document.createElement("textarea");
        ta.value = QUICKSTART.trim();
        document.body.appendChild(ta);
        ta.select();
        document.execCommand("copy");
        ta.remove();
      }
      if (copyLabel) copyLabel.textContent = "Copied";
      if (copyPath) copyPath.setAttribute("d", "M4 12.5 9.2 17.5 20 6.5");
      if (copyLive) copyLive.textContent = "Quickstart commands copied to clipboard";
      setTimeout(() => {
        if (copyLabel) copyLabel.textContent = "Copy";
        if (copyPath) copyPath.setAttribute("d", "M9 9h9a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2H9a2 2 0 0 1-2-2v-9a2 2 0 0 1 2-2ZM5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1");
        if (copyLive) copyLive.textContent = "";
      }, 1800);
    });
  }

  renderBench();
})();
