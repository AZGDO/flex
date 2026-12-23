/* ============================================================================
 * flex — Interactive Explorer, DAG, Fear Workspace & Benchmark Client
 * ============================================================================ */
(() => {
  "use strict";

  const DATA = JSON.parse(document.getElementById("bench-data").textContent);

  const state = {
    view: "1t",
    filter: "all",
    scale: "log",
    showFd: false,
    sortCol: "flex",
    sortDir: "desc",
    customExternal: null,
  };

  // Theme initialization (?theme=light|dark supported)
  const root = document.documentElement;
  const params = new URLSearchParams(window.location.search);
  const savedTheme = (() => {
    try { return localStorage.getItem("flex-theme"); } catch { return null; }
  })();
  const urlTheme = params.get("theme");
  root.setAttribute("data-theme", (urlTheme === "light" || urlTheme === "dark")
    ? urlTheme
    : (savedTheme === "light" || savedTheme === "dark" ? savedTheme : "dark"));

  if (["1t", "10t", "rss", "inproc"].includes(params.get("view"))) state.view = params.get("view");
  if (["all", "sqlite", "lua", "big"].includes(params.get("filter"))) state.filter = params.get("filter");
  if (["log", "linear"].includes(params.get("scale"))) state.scale = params.get("scale");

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
    if (open) drawer.querySelector("a")?.focus();
  }
  if (menuBtn && drawer && scrim) {
    menuBtn.addEventListener("click", () => setDrawer(!drawer.classList.contains("open")));
    scrim.addEventListener("click", () => setDrawer(false));
    drawer.querySelectorAll("a").forEach((a) => a.addEventListener("click", () => setDrawer(false)));
    document.addEventListener("keydown", (e) => {
      if (e.key === "Escape" && drawer.classList.contains("open")) setDrawer(false);
    });
  }

  // Cursor-reactive blade key light & parallax
  const bladeStage = document.getElementById("blade-stage");
  if (bladeStage && !window.matchMedia("(prefers-reduced-motion: reduce)").matches) {
    bladeStage.addEventListener("pointermove", (e) => {
      const r = bladeStage.getBoundingClientRect();
      const nx = (e.clientX - r.left) / r.width;
      const ny = (e.clientY - r.top) / r.height;
      bladeStage.style.setProperty("--lx", (Math.max(0, Math.min(1, nx)) * 100).toFixed(1) + "%");
      bladeStage.style.setProperty("--ly", (Math.max(0, Math.min(1, ny)) * 100).toFixed(1) + "%");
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

  // Hero output preview tabs
  const PREVIEWS = {
    fear: {
      cmd: "flex decompile test_objc_arm64 --function '-[Greeter greet:]' --fear",
      code: `// -[Greeter greet:] @ 0x100000868 | arch=arm64 | insns=10
pub fn f___Greeter_greet__(mut mem: Mem,
    a0: u64, a1: u64, a2: u64,
    a3: u64, a4: u64, a5: u64) -> u64 {
  let __r = Vec.with_capacity<u64>(32u64)
  for _i in 0u64..32u64 { __r.push(0u64) }
  __r[0u64] = a0; __r[1u64] = a1; __r[2u64] = a2
  let __pc: u64 = 0x100000868u64
  while true {
    match __pc {
      0x100000868u64 => {
        mem.sp = fear_sub(mem.sp, 32u64)
        fear_store_u64(mut mem,
          fear_add(mem.sp, 24u64), __r[0u64])
        fear_store_u32(mut mem, fear_add(mem.sp, 12u64),
          fear_trunc(__r[2u64], 32u64))
        __r[8u64] = fear_load_u32(mem, fear_add(mem.sp, 12u64))
        __r[9u64] = fear_load_u64(mem, fear_add(mem.sp, 24u64))
        __r[9u64] = fear_load_u32(mem, fear_add(__r[9u64], 8u64))
        __r[0u64] = fear_trunc(fear_add(
          fear_trunc(__r[8u64], 32u64),
          fear_trunc(__r[9u64], 32u64)), 32u64)
        mem.sp = fear_add(mem.sp, 32u64)
        return __r[0u64]
      },
      _ => { return __r[0u64] },
    }
  }
  return __r[0u64]
}`,
    },
    c: {
      cmd: "flex decompile test_objc_arm64 --function '-[Greeter greet:]'",
      code: `// -[Greeter greet:] @ 0x100000868 | arch=arm64 | insns=10
uint64_t f___Greeter_greet__(
    uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3,
    uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
    uint64_t x0 = a0;
    uint64_t x1 = a1;
    uint64_t x2 = a2;
    uint64_t x8;
    uint64_t x9;
    uint64_t local_18;
    uint64_t local_10;
    uint32_t local_c;

    local_18 = x0;
    local_10 = x1;
    local_c = x2;
    x8 = local_c;
    x9 = local_18;
    x9 = *(uint32_t *)(x9 + 0x8);
    x0 = (uint32_t)(x8 + x9);
    return x0;
}`,
    },
    asm: {
      cmd: "flex disasm test_objc_arm64 --function '-[Greeter greet:]'",
      code: `; -[Greeter greet:] @ 0x100000868
0000000100000868: d10083ff  sub sp, sp, #0x20
000000010000086c: f9000fe0  str x0, [sp, #0x18]
0000000100000870: f9000be1  str x1, [sp, #0x10]
0000000100000874: b9000fe2  str w2, [sp, #0xc]
0000000100000878: b9400fe8  ldr w8, [sp, #0xc]
000000010000087c: f9400fe9  ldr x9, [sp, #0x18]
0000000100000880: b9400929  ldr w9, [x9, #0x8]
0000000100000884: 0b090100  add w0, w8, w9
0000000100000888: 910083ff  add sp, sp, #0x20
000000010000088c: d65f03c0  ret`,
    },
  };

  const previewCmdEl = document.getElementById("preview-cmd");
  const previewCodeEl = document.getElementById("preview-code");
  function setPreview(key) {
    const p = PREVIEWS[key];
    if (!p || !previewCodeEl) return;
    if (previewCmdEl) previewCmdEl.textContent = p.cmd;
    previewCodeEl.textContent = p.code;
    document.querySelectorAll("[data-preview]").forEach((b) => {
      b.setAttribute("aria-selected", String(b.dataset.preview === key));
    });
  }
  document.querySelectorAll("[data-preview]").forEach((b) => {
    b.addEventListener("click", () => setPreview(b.dataset.preview));
  });
  setPreview("fear");

  // Fear Mode workspace explorer
  const WS_FILES = {
    index: `wave  scc  module    va        name       insns  callers  callees  unk
0     0    mod_0000  0x400650  list_sum   11     1        0        0
0     1    mod_0000  0x400680  classify   26     1        0        0
0     2    mod_0000  0x4006e0  sw_sparse  29     1        0        0
1     42   mod_0002  0x400810  main       63     0        4        0

// Bottom-up queue: rename wave-0 leaves first so callers inherit names.
// Full fear_index.tsv exports 14 TSV columns including blood_name,
// size, indirects, string_refs, and flags (e.g. scc-cycle).`,
    types: `namespace fear_out

// Recovered metadata index for Fear Mode refactoring.

// === Demangled Symbols ===
// f__Z14parse_positiveRKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE_cold
//   -> parse_positive(std::__cxx11::basic_string<char, ...> const&).cold
// f__ZN9__gnu_cxx30__throw_concurrence_lock_errorEv
//   -> __gnu_cxx::__throw_concurrence_lock_error()

// === Objective-C Metadata ===
// @interface Greeter (instance_size=24)
//   +0x8  count: i
//   +0x10 label: r*
//   @property count

// === DWARF Structs / Classes / Unions ===
// struct Point (size=8)
//   +0x0 x
//   +0x4 y`,
    prelude: `namespace fear_out

// Flat bounds-checked memory oracle + @overflow(wrap) integer/bit/float ops.
pub struct Mem {
    pub bytes: Vec<u8>
    pub base: u64
    pub sp: u64
    pub last_unknown: u64
    pub last_syscall: u64
    pub halted: bool
}

pub fn fear_add(a: u64, b: u64) -> u64 { ... } // @overflow(wrap)
pub fn fear_load_u32(mem: Mem, addr: u64) -> u64 { ... }
pub fn fear_store_u64(mut mem: Mem, addr: u64, val: u64) { ... }

// Explicit no-invented-semantics markers:
pub fn fear_unknown_mem(mut mem: Mem, id: u64) { ... }
pub fn fear_indirect_call(mut mem: Mem, target: u64, a0: u64, ...) -> u64 { ... }
pub fn fear_trap_kind(kind: str) -> u64 { ... }`,
    mod: `namespace fear_out

// module mod_0001 | wave 0..0 | funcs=18 | SCCs preserved intact

// list_sum @ 0x400650 | insns=11 | unknowns=0 | indirects=0
pub fn f_list_sum(mut mem: Mem, a0: u64, a1: u64, a2: u64, a3: u64, a4: u64, a5: u64) -> u64 {
    let v1: u64 = a0
    let v2: u64 = 0u64
    while true {
        if fear_eq(v1, 0u64) != 0u64 {
            return v2
        }
        v2 = fear_add(v2, fear_load_i64(mem, v1))
        v1 = fear_load_u64(mem, fear_add(v1, 8u64)) // field: Node.next (+0x8)
    }
    return v2
}`,
    pkg: `Package {
    name: "fear_out",
    version: "0.1.0",
    entry: "fear_out.main",
}`,
  };

  const wsCodeEl = document.getElementById("ws-code");
  function setWsFile(key) {
    if (!wsCodeEl || !WS_FILES[key]) return;
    wsCodeEl.textContent = WS_FILES[key];
    document.querySelectorAll("[data-ws]").forEach((b) => {
      b.setAttribute("aria-selected", String(b.dataset.ws === key));
    });
  }
  document.querySelectorAll("[data-ws]").forEach((b) => {
    b.addEventListener("click", () => setWsFile(b.dataset.ws));
  });
  setWsFile("types");

  // 15-package DAG inspector
  const PKG_INFO = {
    core:      ["core — zero deps: IDs, RegSet (256-bit), BitSet, Worklist, FxHash + U64Map, zero-alloc Bytes formatters, frozen Insn & FuncGraph.", "0 steady-state allocs"],
    image:     ["image — zero deps: zero-copy ELF64/32, PE32+/32, Mach-O 64 (thin/fat), ObjC, DWARF v2–v5, PDB MSF 7.00, C++/Rust/MSVC demangler.", "16/16 byte-exact"],
    ir:        ["ir — depends on core: SoA SSA Function, AbiDesc (SysV/Win64/Darwin), compact Summary, reusable Cfg & DomTree.", "reused via clear()"],
    x86:       ["x86 — depends on core: flat L1D table decoder (2,204 encodings, 2,159 templates) + Intel-syntax formatter.", "0 errors / 8.06M insns"],
    arm64:     ["arm64 — depends on core: AArch64 decoder, formatter, Fear Mode Blood emitter, structured C emitter (stack-slot & ADRP folding).", "12/12 tests passed"],
    multiarch: ["x86_32 / arm32 / riscv64 / mips — 4 standalone packages depending only on core: decoders, formatters, and direct Fear Mode emitters.", "50/50 tests passed"],
    lift:      ["lift — depends on core, ir, x86: direct x86 -> SoA SSA lifting, flag liveness & fusion, epoch GVN, Braun block params.", "56 ns/insn microbench"],
    discover:  ["discover — depends on core, image, x86: parallel PoolTasks discovery, settle loop, jump tables, monotonic gap scan.", "99.91% exact"],
    opt:       ["opt — depends on core, ir: @overflow(wrap) bitwidth-exact eval, cascading DCE, dirty_slots stack promotion, Summary.", "no oversized memset"],
    structure: ["structure — depends on core, ir: LoopForest, Regions (If/Switch/Loop), Lengauer–Tarjan doms, verify + flat fallback.", "62/62 tests passed"],
    emit:      ["emit — depends on core, ir, structure: zero-AST C & Fear Mode Blood emitters, fear_prelude.blood, fear_fold.blood offset notes.", "21/21 tests passed"],
    cli:       ["cli (flex) — depends on all: Tarjan SCC wave scheduler, coarse n_buckets PoolTasks, Fear cluster/index, multi-arch driver.", "1T == 10T exact"],
  };

  const dagTextEl = document.getElementById("dag-detail-text");
  const dagChipEl = document.getElementById("dag-detail-chip");
  function selectPkg(pkg) {
    const info = PKG_INFO[pkg];
    if (!info) return;
    if (dagTextEl) dagTextEl.textContent = info[0];
    if (dagChipEl) dagChipEl.textContent = info[1];
    document.querySelectorAll(".dag-node").forEach((n) => {
      n.classList.toggle("active", n.dataset.pkg === pkg);
    });
  }
  document.querySelectorAll(".dag-node").forEach((n) => {
    n.addEventListener("click", () => selectPkg(n.dataset.pkg));
    n.addEventListener("keydown", (e) => {
      if (e.key === "Enter" || e.key === " ") {
        e.preventDefault();
        selectPkg(n.dataset.pkg);
      }
    });
  });

  // Tabbed CLI quickstart + copy button
  const CLI_SNIPPETS = {
    build: `# Build flex with peak LLVM optimizations (Blood 0.0.19+)
blood build cli.main --release --opt 3 --lto full -o ./flex

# Inspect binary headers, symbols, demangled counts & metadata
./flex info sqlite-musl-O2

# List discovered functions (exact TSV)
./flex functions sqlite-musl-O2

# Export all functions to a single C file across all cores
./flex export sqlite-musl-O2 --out out.c --single-file --jobs 10`,
    fear: `# Export an SCC-clustered, blood check-clean Blood workspace
./flex export sqlite-musl-O2 --out out_fear --fear --jobs 10

# Run the Blood compiler as a refactoring oracle on the output
cd out_fear && blood check

# Or emit a single self-contained .blood file
./flex export m-musl-O2 --out out_fear.blood --lang blood --single-file`,
    arm64: `# Inspect Mach-O 64 (thin or universal fat) with ObjC & DWARF
./flex info test_objc_arm64
./flex info test_cpp_arm64.dSYM/Contents/Resources/DWARF/test_cpp_arm64

# List & disassemble real Apple Silicon ARM64 ObjC / C++ methods
./flex functions test_objc_arm64
./flex disasm test_objc_arm64 --function '-[Greeter greet:]'

# Decompile ARM64 to structured C or Fear Mode Blood
./flex decompile test_objc_arm64 --function '-[Greeter greet:]'
./flex export test_objc_arm64 --out fear_objc --fear`,
    multi: `# Inspect, disassemble, and export ELF32/64 & PE32 targets
# Supports x86-32, ARM32, AArch64, RISC-V 64, and MIPS32/64 (LE & BE)
./flex info firmware_mips_be.elf
./flex functions app_rv64.elf
./flex disasm app_arm32.elf --function main
./flex export legacy_win32.exe --out out_x86_32 --fear`,
  };

  const quickCodeEl = document.getElementById("quickstart-code");
  function setCliTab(key) {
    if (!quickCodeEl || !CLI_SNIPPETS[key]) return;
    quickCodeEl.textContent = CLI_SNIPPETS[key];
    document.querySelectorAll("[data-cli]").forEach((b) => {
      b.setAttribute("aria-selected", String(b.dataset.cli === key));
    });
  }
  document.querySelectorAll("[data-cli]").forEach((b) => {
    b.addEventListener("click", () => setCliTab(b.dataset.cli));
  });
  setCliTab("build");

  const copyBtn = document.getElementById("copy-quickstart");
  const copyLabel = document.getElementById("copy-label");
  const copyLive = document.getElementById("copy-live");
  const copyPath = document.getElementById("copy-icon-path");
  const ICON_COPY = "M9 9h9a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2H9a2 2 0 0 1-2-2v-9a2 2 0 0 1 2-2ZM5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1";
  const ICON_CHECK = "M4 12.5 9.5 18 20 6";
  if (copyBtn && quickCodeEl) {
    copyBtn.addEventListener("click", async () => {
      try {
        await navigator.clipboard.writeText(quickCodeEl.textContent);
        if (copyLabel) copyLabel.textContent = "Copied";
        if (copyPath) copyPath.setAttribute("d", ICON_CHECK);
        if (copyLive) copyLive.textContent = "Commands copied to clipboard";
        setTimeout(() => {
          if (copyLabel) copyLabel.textContent = "Copy";
          if (copyPath) copyPath.setAttribute("d", ICON_COPY);
        }, 1600);
      } catch {
        if (copyLive) copyLive.textContent = "Copy failed";
      }
    });
  }

  // Benchmarks (kept accurate, compact, secondary)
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
  function fmtRatio(other, flex) {
    if (other == null || flex == null || flex <= 0) return "—";
    const r = other / flex;
    return r >= 100 ? Math.round(r) + "×" : r.toFixed(1) + "×";
  }
  function escapeHtml(s) {
    return String(s).replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
  }
  function matchesFilter(row) {
    if (state.filter === "sqlite") return row.name.startsWith("sqlite");
    if (state.filter === "lua") return row.name.startsWith("lua");
    if (state.filter === "big") return row.name.startsWith("big-");
    return true;
  }
  function scaleFrac(val, maxVal, minVal) {
    if (val == null || val <= 0 || maxVal <= 0) return 0;
    if (state.scale === "linear") return Math.max(0.015, Math.min(1, val / maxVal));
    const lo = Math.log10(Math.max(1, minVal * 0.5));
    const hi = Math.log10(Math.max(lo + 0.5, maxVal * 1.15));
    return Math.max(0.025, Math.min(1, (Math.log10(Math.max(1, val)) - lo) / (hi - lo)));
  }

  function getActiveRows() {
    const src = state.view === "inproc" ? DATA.inproc : DATA.exports;
    const rows = src.filter(matchesFilter).map((r) => {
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
      const refKind = idaVal != null ? "IDA" : (ghidraVal != null ? "Gh*" : (fdVal != null ? "fd" : null));
      return { ...r, flexVal, fdVal, idaVal, ghidraVal, refVal, refKind, ratio: flexVal > 0 && fdVal != null ? fdVal / flexVal : 0, isMemory };
    });

    rows.sort((a, b) => {
      let av = a.flexVal ?? -1, bv = b.flexVal ?? -1;
      if (state.sortCol === "name") { av = a.name; bv = b.name; }
      else if (state.sortCol === "funcs") { av = a.funcs || 0; bv = b.funcs || 0; }
      else if (state.sortCol === "fd") { av = a.fdVal ?? -1; bv = b.fdVal ?? -1; }
      else if (state.sortCol === "ida") { av = a.idaVal ?? -1; bv = b.idaVal ?? -1; }
      else if (state.sortCol === "ghidra") { av = a.ghidraVal ?? -1; bv = b.ghidraVal ?? -1; }
      else if (state.sortCol === "ratio") { av = a.ratio; bv = b.ratio; }
      if (av < bv) return state.sortDir === "asc" ? -1 : 1;
      if (av > bv) return state.sortDir === "asc" ? 1 : -1;
      return 0;
    });
    return rows;
  }

  const chartEl = document.getElementById("bench-chart");
  const tbodyEl = document.getElementById("bench-tbody");
  const noteEl = document.getElementById("bench-note");
  const colFlexEl = document.getElementById("col-flex");
  const colFdEl = document.getElementById("col-fd");
  const colRatioEl = document.getElementById("col-ratio");

  function renderBench() {
    document.querySelectorAll("[data-view]").forEach((b) => b.setAttribute("aria-pressed", String(b.dataset.view === state.view)));
    document.querySelectorAll("[data-filter]").forEach((b) => b.setAttribute("aria-pressed", String(b.dataset.filter === state.filter)));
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
    document.querySelectorAll(".fd-only").forEach((el) => { el.hidden = !state.showFd; });

    const isMemory = state.view === "rss";
    const fmt = isMemory ? fmtRss : fmtTime;
    if (colFlexEl) colFlexEl.textContent = isMemory ? "flex RSS" : "flex";
    if (colFdEl) colFdEl.textContent = isMemory ? "fd RSS" : "fast-decomp";
    if (colRatioEl) colRatioEl.textContent = isMemory ? "RAM ratio" : "vs fd";

    if (noteEl) {
      if (state.view === "1t") noteEl.innerHTML = '<strong>Single-thread export (--jobs 1):</strong> <code>lua-musl-O2</code> 126 ms · <code>sqlite-musl-O2</code> 400 ms · <code>big-elf-musl</code> (35,941 fn) 5.78 s.';
      else if (state.view === "10t") noteEl.innerHTML = '<strong>10-thread export (--jobs 10):</strong> <code>lua-musl-O2</code> 90.9 ms · <code>sqlite-musl-O2</code> 207.7 ms · <code>big-elf-musl</code> 4.68 s (1.23 s in-process; write spikes remain on 36K+ fn outputs).';
      else if (state.view === "rss") noteEl.innerHTML = '<strong>Peak RSS:</strong> <code>m-pe</code> 7 MB · <code>lua</code> 26–27 MB · <code>sqlite-O2</code> 91 MB · <code>sqlite-O3</code> 103 MB.';
      else noteEl.innerHTML = '<strong>In-process null-sink (10T):</strong> <code>m-musl-O2</code> 8.0 ms · <code>lua-musl-O2</code> 62.3 ms · <code>sqlite-musl-O2</code> 168.3 ms · <code>big-elf-musl</code> 1.23 s.';
    }

    const rows = getActiveRows();
    if (!rows.length) {
      chartEl.innerHTML = '<div class="empty-row">No fixtures match this filter.</div>';
      tbodyEl.innerHTML = "";
      return;
    }
    let maxVal = 0, minVal = Infinity;
    for (const r of rows) {
      for (const v of [r.flexVal, r.fdVal, r.idaVal, r.ghidraVal]) {
        if (v != null && v > 0) {
          if (v > maxVal) maxVal = v;
          if (v < minVal) minVal = v;
        }
      }
    }

    const barHtml = (cls, val, title) => val != null && val > 0
      ? `<div class="bar-track" title="${escapeHtml(title)}"><div class="bar-fill ${cls}" style="transform:scaleX(${scaleFrac(val, maxVal, minVal).toFixed(4)})"></div></div>`
      : "";

    chartEl.innerHTML = rows.map((r) => `
      <div class="chart-row">
        <div class="chart-label" title="${escapeHtml(r.name)}">${escapeHtml(r.name)}</div>
        <div class="chart-bars">
          ${barHtml("bar-flex", r.flexVal, `flex: ${fmt(r.flexVal)}`)}
          ${barHtml("bar-fd", r.fdVal, `fast-decomp: ${fmt(r.fdVal)}`)}
          ${barHtml("bar-ida", r.idaVal, `IDA Pro 9.4: ${fmt(r.idaVal)}`)}
          ${barHtml("bar-ghidra", r.ghidraVal, `Ghidra 12.2*: ${fmt(r.ghidraVal)}`)}
        </div>
        <div class="chart-ratio">${r.refVal != null ? `${fmtRatio(r.refVal, r.flexVal)} ${r.refKind}` : escapeHtml(fmt(r.flexVal))}</div>
      </div>
    `).join("");

    tbodyEl.innerHTML = rows.map((r) => `
      <tr>
        <td class="mono">${escapeHtml(r.name)}</td>
        <td class="num">${(r.funcs || 0).toLocaleString()}</td>
        <td class="num mono">${fmt(r.flexVal)}</td>
        <td class="num mono fd-only"${state.showFd ? "" : " hidden"}>${fmt(r.fdVal)}</td>
        <td class="num mono fd-only"${state.showFd ? "" : " hidden"}>${r.fdVal != null ? fmtRatio(r.fdVal, r.flexVal) : "—"}</td>
        <td class="num mono">${fmt(r.idaVal)}</td>
        <td class="num mono">${fmt(r.ghidraVal)}</td>
      </tr>
    `).join("");
  }

  document.querySelectorAll("[data-view]").forEach((b) => {
    b.addEventListener("click", () => { state.view = b.dataset.view; syncUrl(); renderBench(); });
  });
  document.querySelectorAll("[data-filter]").forEach((b) => {
    b.addEventListener("click", () => { state.filter = b.dataset.filter; syncUrl(); renderBench(); });
  });
  document.getElementById("scale-toggle")?.addEventListener("click", () => {
    state.scale = state.scale === "log" ? "linear" : "log";
    syncUrl();
    renderBench();
  });
  document.getElementById("fd-toggle")?.addEventListener("click", () => {
    state.showFd = !state.showFd;
    renderBench();
  });
  document.querySelectorAll("[data-sort]").forEach((b) => {
    b.addEventListener("click", () => {
      const col = b.dataset.sort;
      if (state.sortCol === col) state.sortDir = state.sortDir === "asc" ? "desc" : "asc";
      else { state.sortCol = col; state.sortDir = col === "name" ? "asc" : "desc"; }
      renderBench();
    });
  });

  const jsonToggle = document.getElementById("json-toggle");
  const jsonDrawer = document.getElementById("json-drawer");
  const jsonInput = document.getElementById("json-input");
  const jsonApply = document.getElementById("json-apply");
  const jsonError = document.getElementById("json-error");
  jsonToggle?.addEventListener("click", () => {
    const open = jsonDrawer.classList.toggle("open");
    jsonToggle.setAttribute("aria-expanded", String(open));
  });
  jsonApply?.addEventListener("click", () => {
    try {
      const parsed = JSON.parse(jsonInput.value || "{}");
      if (!parsed || typeof parsed !== "object") throw new Error("Expected JSON object keyed by fixture name.");
      state.customExternal = parsed;
      jsonError.textContent = "";
      renderBench();
    } catch (err) {
      jsonError.textContent = err.message || "Invalid JSON";
    }
  });

  renderBench();
})();
