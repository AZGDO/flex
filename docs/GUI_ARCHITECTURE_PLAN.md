# `flex` Native GUI — IDA-Parity Architecture & Engineering Plan (`blood-ui`)

> **Locked Visual Identity:** **`Tempered Steel`** (Dark Obsidian Steel default + Brushed Mineral Light, from [docs/styles.css](styles.css) & [docs/favicon.svg](favicon.svg); see companion [GUI_DESIGN_SPEC.md](GUI_DESIGN_SPEC.md)).
> **Target Runtime:** Pure **Blood (`0.0.19+`)** native desktop GUI using **`pkg/ui` (`blood-ui`)** (Metal on macOS arm64, Vulkan/wgpu on Linux), matching **IDA Pro 9.x + Hex-Rays Decompiler** capability while preserving `flex`'s core invariants (zero external C bloat, byte-exact determinism `1T == 10T`, honest `OP_UNKNOWN` / `OP_INDIRECT_JUMP` semantics, sub-second throughput) and adding `flex`'s unique **Fear Mode live compiler-checked refactoring studio (`blood check`)** plus **signature Apple-grade 120Hz animations**.

---

## 1. Strategic Foundation: Existing `flex` Engine vs. IDA Pro Parity

Today, `flex` ([workspace.blood](../workspace.blood), [ARCHITECTURE.md](../ARCHITECTURE.md)) is a **15-package acyclic batch CLI decompiler** (~2.0 MiB binary, zero external dependencies) that outperforms IDA Pro 9.4 by **80–635×** on static export (`sqlite-musl-O2`: `207.7 ms` / `91 MB` RSS vs. IDA Pro 9.4 `131.88 s` / `540 MB` RSS).

Turning `flex` into a full IDA-grade interactive native GUI requires **six foundational layers**:

| Pillar | `flex` Today | IDA Pro 9.x + Hex-Rays Parity + Beyond-IDA Target | Blood `0.0.19` Implementation |
| :--- | :--- | :--- | :--- |
| **1. Persistent `.flx` Database** | Ephemeral `image.Image` + `discover.Program`; read-only TSV sidecar ([cli/symbols.blood](../cli/symbols.blood)) | Single-file ACID project storing user renames, comments, types, structs, operand formats, code/data overrides, patches, bookmarks, undo history, snapshots | New `db` package over Blood's pure-Blood SQLite 3 engine **`pkg/bsqlite`** (WAL mode, transactional undo/redo log, zero-copy `ReadMap` patch overlay) |
| **2. Reactive Incremental Engine** | Whole-binary wave export ([cli/pipeline.blood](../cli/pipeline.blood)); full `discover`/`lift` x86-64 only while other 5 archs use symbol ranges ([cli/multiarch.blood](../cli/multiarch.blood)) | `< 5 ms` single-function re-decompile on `N`/`Y`/`T`/`C`/`D`/`U`/`P`; full CFG + SSA across all 6 architectures + Raw Binary/Firmware loader | New `session` dirty-SCC incremental scheduler + unified `ArchIsa` across x86-64, AArch64, x86-32, ARM32/Thumb-2, RV64, MIPS32/64 + Raw loader |
| **3. Bidirectional `VA ↔ IR ↔ C/Fear` Source Maps** | [emit/emit.blood](../emit/emit.blood) & [emit/fear.blood](../emit/fear.blood) stream text without token↔VA maps | Synchronized Disasm ↔ CFG Graph ↔ C / Fear Blood ↔ Hex (`Tab`/`F5`): clicking any expression, local, field, or instruction highlights all linked views & targets `N`/`Y`/`X`/`T` cleanly | Compact `emit.SourceMap` (`byte_start, byte_len, va, block_id, ir_inst, entity_kind, entity_id`) bound 1:1 to `ui.tokens.RichDoc.push_text_tagged(..., tag)` for `O(1)` hit-testing |
| **4. Types, Xrefs, FLIRT & BinDiff** | Read-only DWARF/PDB/ObjC/RTTI parsers + regex offset comments ([emit/fear_fold.blood](../emit/fear_fold.blood)) | Mutable Local Types (`Shift+F1`), Structs/Enums (`Shift+F9`/`F10`), Stack Frame (`Ctrl+K`), Code+Data+Vtable Xrefs (`X`), Call Graph, FLIRT signatures, BinDiff | New `types`, `xrefs`, `sig`, `bindiff` packages leveraging Blood **`pkg/graph`** (`CsrDiGraph`), **`pkg/diff`**, **`pkg/fuzzy`** (`scan_ascii_records`) |
| **5. Debugger, Scripting & Fear Studio** | CLI batch commands only | Live GDB RSP / LLDB / ptrace / Mach debugger, Blood/Python/MCP scripting console, plus **Fear Mode Live Studio** (SCC wave queue + background `blood check` squiggles) | New `dbg`, `script` (`pkg/jsonrpc`, `pkg/pty`, `ui.terminal`) + Fear live compiler oracle worker |
| **6. 120Hz `blood-ui` Workbench & Signature Motion** | No GUI | Multi-window docking (`ui.app.Runner`), 120Hz (`< 8.33 ms`) Fenwick `ui.VList`, Sugiyama CFG Graph View, plus bespoke Apple-grade Startup, Analysis, Function-Discovery & Fear-Mode animations | New `workbench` + `gui` (`pkg/ui`, `pkg/ui/app`, `ui.motion`, `ui.canvas`, `ui.View.paint_rect`/`paint_text`, `ui.desktop`, `ui.kit`) |

---

## 2. Extended Acyclic Workspace DAG

Keep `cli` zero-GUI and zero-FFI (~2.0 MiB standalone CLI) while `gui` (`flex-gui`) links the interactive engine and `pkg/ui`:

```text
core ─┬─► ir ──────────────┬─► lift ──► opt ───────────────────┐
      ├─► x86/x86_32/arm64 ├─► structure ──► emit (+SourceMap) ┤
      │   /arm32/rv64/mips │                                   │
image ┴─► discover (multi) ┴─► xrefs ──┐                       │
      └─► types ───────────────────────┴─► db (pkg/bsqlite) ───┴─► session
                                                                      │
          ┌───────────────────────────┬───────────────────────────────┴────────┐
          ▼                           ▼                                        ▼
     sig / bindiff                   dbg                                    script
          └───────────────────────────┴──────────────────► workbench ◄─────────┘
                                                               │
                                                  ┌────────────┴────────────┐
                                                  ▼                         ▼
                                            gui (pkg/ui)             tui_app (pkg/tui)
```

### Blood `0.0.19` Built-In Packages Used (`source: .Blood`)
- **`ui`, `ui.app`, `ui.tokens`, `ui.kit`, `ui.desktop`:** GPU-accelerated Metal/Vulkan rendering, `ui.app.Runner<WinId, Msg>` multi-window shell, Fenwick `ui.VList`, `RichDoc` tagged spans, `ui.canvas.Ctx`, `ui.SharedDocument`, `ui.motion` WWDC18 springs, DTCG OKLCH `ui.tokens`, native file open/save/clipboard/notifications.
  - `gui/package.blood` manifest requires: `Dep { name: "ui", source: .Blood, allow_ffi: true, allow_callbacks: ["blood_ui_live_relayout_cb"] }` and `Dep { name: "ui.app", source: .Blood, allow_ffi: true }`.
- **`bsqlite` (`sql.sqlite`):** Pure-Blood ACID SQLite 3 for `.flx` databases, snapshots, and undo journals.
- **`fuzzy`:** `fuzzy.Matcher.scan_ascii_records` over flat `\n`-packed symbol/function/string buffers (`50k–200k+` rows in `< 1 ms`, zero per-row heap allocs).
- **`graph`:** `CsrDiGraph`, SCCs, dominators, shortest path (`path_to`), Sugiyama CFG layout core.
- **`diff`:** Side-by-side & unified binary/function/C/Fear diffing (`BinDiff` + external workspace reload diff).
- **`syntax`:** Incremental syntax lexing for Local Types C headers, Fear `.blood` editor, and script console.
- **`ui.terminal`, `pty`, `vt`:** Native GPU terminal pane for Blood/Python REPL, Fear `blood check` / `blood test`, and debugger console.
- **`jsonrpc`, `toml`:** JSON-RPC 2.0 server (IDAPython bridge, headless automation, opt-in MCP) and TOML keymaps/layouts.

---

## 3. `.flx` ACID Database & Incremental Session Engine

### 3.1 `.flx` SQLite Schema (`db/schema.blood` via `pkg/bsqlite`)
- `meta(key, val)`: container format, arch, ABI, `image_base`, SHA-256, `flex` version, optional compressed binary snapshot.
- `segments(id, name, start_va, end_va, file_off, perm, seg_class)`
- `items(va, len, kind, flags, op_repr)`: `CODE / DATA / STR / STRUCT / ALIGN / UNK` + per-operand display format (`hex / dec / oct / bin / char / enum / stroff / neg / inv`).
- `functions(id, entry_va, end_va, flags, source, scc_id, wave, proto_id, frame_id)`
- `names(va, name, demangled, is_user, scope_fn)`
- `comments(va, kind, text)`: regular (`:`), repeatable (`;`), anterior (`Ins`), posterior (`Shift+Ins`), decompiler-line (`/`).
- `xrefs(from_va, to_va, kind, is_user)`: call, tail-call, jmp, cond-jmp, switch, data-read, data-write, offset, pointer/vtable, string.
- `types(id, name, kind, size, align, def_blob, source)`: struct, union, enum, typedef, function prototype (seeded from DWARF/PDB/ObjC/RTTI + C header parser).
- `patches(va, orig_byte, patched_byte, note)`
- `bookmarks(id, va, slot, label, created_ns)`
- `undo_log(seq, tx_id, op_kind, payload, inverse, ts_ns)` + `snapshots(id, label, undo_seq, created_ns, db_delta)`.

### 3.2 Hot-Memory Architecture & Background Pipeline
- **Zero SQLite queries in `draw()`:** Hydrate compact SoA caches (`core.U64Map`, sorted `Vec<FuncRec>`, flat `\n`-packed `FuzzyNamePool`, CSR `XrefGraph`) into `Session`. Mutations update in-memory caches synchronously (`< 0.1 ms`) and stream durable commits asynchronously to a dedicated `bsqlite` writer task over `std.sync.Channel<DbWriteOp>`.
- **Progressive Streaming Analysis (`std.tasks.PoolTasks`):**
  1. **Stage 0 (`0–2 ms`):** Zero-copy `mmap`, header/section/segment parse → immediately illuminates **Navigation Band**, **Hex View**, **Imports/Exports/Strings** and starts the **Binary Analysis Caliper Animation**.
  2. **Stage 1 (`5–180 ms`):** Parallel `discover` waves stream `AnalysisEvent.FunctionsDiscovered { wave, count, ranges }` to the UI (`30 ms` throttled `Runner.wake_now()`), driving the **Function Discovery Frontier Animation** and populating `ui.VList` progressively so `main` is clickable before full discovery ends.
  3. **Stage 2 (background):** Code+Data+Vtable+String Xrefs, DWARF/PDB/ObjC/RTTI hydration, FLIRT signature matching, and bottom-up Tarjan SCC `ir.Summary` waves.
  4. **Priority Interactive Preemption:** Navigating to any function preempts background waves to decompile that function + direct callees in `< 4 ms`.

---

## 4. 120Hz `blood-ui` Rendering, Optimization & Animation Engine

### 4.1 Hard Frame & Allocation Budgets
- **Frame Budget:** `8.33 ms` at `120 Hz` (`~4–5 ms` safe app budget on Apple Silicon ProMotion).
- **Zero Steady-State Allocations:** Pre-allocate & reuse per-pane `RichDoc`, `RichLayout`, `std.bytes.Bytes`, and `Vec<PaintRect>` buffers via `.clear()`; enforce via `ui.Window.headless` + `std.perf.heap_allocs() == before` tests after 2 warmup frames.
- **Zero Idle GPU Wakeups:** `ui.app.Runner` sleeps at `DEFAULT_IDLE_WAIT_MS` (`60_000 ms`) whenever no spring, analysis wave, or live animation is active.
- **Subtree Memoization:** Wrap independent panes in `ui.View.col_rev` / `ui.View.begin_memo` keyed by `(pane_id, data_rev, cursor_rev, theme_rev)` so scrolling Disasm never rebuilds Functions, Hex, or Xrefs.

### 4.2 High-Scale Views Built on Exact `pkg/ui` Primitives
1. **Multi-Window Docking (`ui.app.Runner<WinId, Msg>`):** Binary split docking tree (`Split | TabGroup`) + tear-off `Standard`/`FloatingPanel` secondary windows synced to one `ActiveCursor { va, func_id, token_tag }`. Drag-resizing splitters via `ui.View.on_drag` + `ui.PointerCursor.ResizeEW/NS` at `0ms` direct manipulation.
2. **Virtualized Dense Lists (`ui.VList` + `RichDoc`):**
   - Functions (`50k+`), Strings (`100k+`), Linear Disassembly (`8M+` insns), Hex (`100 MB+`), Xrefs all run on Fenwick-tree `ui.VList` materializing only visible rows + `8` overscan rows.
   - `RichDoc.push_text_tagged(text, style_ix, tag)` binds every token to `SourceMap[tag]` for `O(1)` click/hover occurrence highlighting and synchronized Disasm ↔ CFG ↔ C/Fear ↔ Hex cursor tracking.
3. **Interactive CFG Graph View (Mitigating `ui.canvas.CTX_STROKES = 256`):**
   - **Layout:** Pure-Blood Sugiyama hierarchical layout (`workbench/cfg_layout.blood`: back-edge reversal via `ir.DomTree`, longest-path layering, barycentric crossing minimization, Brandes–Köpf X-alignment, orthogonal Manhattan + cubic Bezier edge routing with `3.5px` crossing halos). Cached per `(func_id, rev)`.
   - **Hybrid GPU Render:** Basic-block nodes draw via direct instanced **`ui.View.paint_rect` + `ui.View.paint_text`** (`ui.Scene.reserve_paint` / `reserve_paint_text`), bypassing `ui.canvas` caps & layout-tree overhead; LOD switches `< 0.45×` zoom to condensed wireframes. Visible edges & arrowheads chunk across stacked **`ui.canvas_static`** layers (`≤ 200` strokes / `≤ 100` tris per chunk) so **0 edges are ever dropped**, even on 500-block switch functions.
   - **Minimap (`160×110px`):** Pre-rasterized `ui.Window.upload_image` block overview + live 4-primitive `ui.canvas` viewport frame; click/drag pans camera smoothly.
4. **Linear Address Navigation Band (`14px`):** Pre-binned `1px`-resolution RGBA texture uploaded via `ui.Window.upload_image` / `replace_image` (re-uploaded only when segments/discovery/patches mutate) + `ui.canvas` overlay for live VA needle (`TriInst`), active analysis scan beam, and `OP_UNKNOWN` protruding ticks.
5. **Apple-Grade Motion & Signature Animation Subsystem (`gui/motion_fx.blood`):**
   - Built directly on **`ui.motion`** (`Spring { duration, bounce }`, `SWIFT`, `SETTLE`, `SNAP`, `Curve.Snap`), **`v.spring(name, target, token)`**, **`ui.canvas.Ctx`** (`line`, `quad_bezier`, `cubic_bezier`, `pulse`, `arc`, `ring`, `tri_solid`, `StrokeStyle.sliced`), and **velocity-regulated scalar progress clocks** (zero discrete state-teleport glitches when fast binaries finish in `< 100 ms`!).
   - See [GUI_DESIGN_SPEC.md](GUI_DESIGN_SPEC.md) §5 for the full choreography spec of all 4 bespoke animations (**Startup Snap-Blade Assembly**, **Binary Analysis Caliper Strata Scan**, **Function Discovery Frontier Crystallization**, and **Fear Mode SCC Wave & Oracle Lock-In**).

---

## 5. Complete IDA Pro + Hex-Rays Feature Parity Checklist

- **Loaders:** ELF32/64, PE32/32+, Mach-O (thin/fat), Raw Binary/Firmware/Shellcode (manual arch/endian/base VA/entry), COFF/ar, manual rebase & segment creation.
- **Multi-Arch Discovery & Decompilation:** Unified `discover` + `lift` + `opt` + `structure` + `emit` (`SourceMap`) across x86-64, AArch64, x86-32, ARM32/Thumb-2, RV64, MIPS32/64.
- **Interactive Disassembly & CFG:** Linear View + Graph View (`Space`), bytes/stack-delta columns, operand format toggles (`H` hex, `R` char, `M` enum, `T` struct offset, `O` offset, `_` invert), `C`/`D`/`A`/`U`/`P`/`E` code/data/string/function redefinition, jump-table fixup, `noreturn` toggle.
- **Synchronized Decompiler (`Tab` / `F5`):** Structured C + Fear Mode Blood + SSA IR Inspector; rename locals/globals/functions (`N`), set signature/type (`Y`), hide casts (`\`), collapse blocks, repeatable/local/decompiler comments (`;`, `:`, `/`), automatic DWARF/PDB/ObjC/RTTI/user struct field folding.
- **Navigation & Search:** `14px` Nav Band + entropy mode, `⌘K` Command Palette & `G` Goto (`pkg/fuzzy`), `Esc`/`⌘[`/`⌘]` history stack, masked byte search (`Alt+B`, e.g. `48 89 ?? 24`), immediate search (`Alt+I`), text/regex search (`Alt+T`), Bookmarks (`Alt+M`), Problems panel (`OP_UNKNOWN`, `OP_INDIRECT_JUMP`, unproven tables).
- **Xrefs & Graphs:** Full Code+Data+Vtable+String Xrefs (`X` modal with inline disasm preview), Call Graph (`Ctrl+F12`), Xrefs Chart, Proximity Browser, Shortest Call Path Finder (`A → B`).
- **Types & Stack Frame:** Local Types (`Shift+F1`), Struct/Union editor (`Shift+F9`), Enum editor (`Shift+F10`), Stack Frame layout editor (`Ctrl+K`), C header parser (`Ctrl+F9`), built-in POSIX/Win32/Darwin type packs.
- **Hex & Patching:** Synchronized Hex View (8/16/32 B/row, live type inspector u8..u64/f32/f64/UTF-8/16), byte editing (`F2`), inline patching/assemble, Patch Manager, Apply Patches to File.
- **FLIRT Signatures & BinDiff:** Masked prefix + CRC16 + CFG-hash library recognizer (`sig`: musl/glibc/OpenSSL/CRT) + structural binary/function diffing (`bindiff` via `pkg/graph` + `pkg/diff`).
- **Live Debugger (`dbg`):** GDB RSP (QEMU/gdbserver/LLDB-server/OpenOCD) + local `ptrace`/Mach attach; live Registers (delta-highlighted), Stack, Memory, Threads, Modules, Breakpoints/Watchpoints, CFG trace overlay, and Memory-Snapshot-to-`.flx` static decompilation.
- **Scripting, Plugins, MCP & Fear Mode Studio:** Native Blood plugin SDK, embedded `ui.terminal`/`pkg/pty` console, JSON-RPC 2.0 + IDAPython-compat bridge, opt-in AI Assist drawer (reviewable diff/rename cards gated by `blood check`), and full **Fear Mode Studio** (SCC module tree, 14-column bottom-up wave tracker, `ui.View.editor` live `blood check` / `blood test` squiggles).

---

## 6. Phased Milestones (`M0` → `M7`)

- **M0 — `blood-ui` Shell, `Tempered Steel` DTCG Tokens & Startup Animation:** Workspace packages `workbench` + `gui`; verified Dark/Light `Tempered Steel` DTCG tokens; multi-window docking shell (`ui.app.Runner`); native Open dialog (`ui.desktop`); `0ms` `⌘K`; **Startup Snap-Blade Assembly animation**; `0` steady-state heap alloc test; headless macOS Metal PNG snapshot harness.
- **M1 — Async Engine, Navigation Band, Analysis/Discovery Animations & Core Read Views:** Progressive streaming `session` pipeline; `14px` Nav Band + **Binary Analysis Caliper & Function Discovery Frontier animations**; `ui.VList` Functions (`pkg/fuzzy`), Imports, Exports, Strings, Segments, Problems; synchronized Linear Disassembly (`RichDoc` tagged tokens) + Hex View + `G` Goto + `Esc` history.
- **M2 — Interactive CFG Graph View, Xrefs & Synchronized C/Fear Decompiler:** `xrefs` CSR engine + `0ms` `X` modal; Sugiyama CFG Graph (`Space`, chunked `ui.canvas` + `paint_rect`/`paint_text` + `160×110` minimap); `emit/source_map.blood` bidirectional sync; Split Disasm ↔ C / Fear Blood / SSA IR (`Tab`/`F5`).
- **M3 — `.flx` ACID Database (`pkg/bsqlite`), Live Editing & Local Types:** Full `.flx` save/load + transactional Undo/Redo + Snapshots; `N`/`Y`/`T`/`;`/`:`/`H`/`R`/`M`/`C`/`D`/`A`/`U`/`P` live editing (`< 5 ms` incremental re-decompile); `types` C parser + Struct/Enum/Stack Frame editors; unified multi-arch `discover`/`lift` (AArch64 first).
- **M4 — Fear Mode Studio (+ Wave/Oracle Animations), Raw Loader & All 6 Archs:** Full Fear Studio (SCC tree, 14-col wave queue, `ui.View.editor` + live background `blood check`/`blood test` + **SCC Wave Lattice & Oracle Lock-In animation**); Raw Binary/Firmware loader; complete unified `discover`/`lift` for x86-32, ARM32/Thumb-2, RV64, MIPS32/64; Call Graph & Proximity Browser; tear-off multi-window sync.
- **M5 — Patching, FLIRT Signatures, BinDiff & Scripting/MCP:** Hex/Asm patching + binary patch export; `sig` FLIRT engine; `bindiff` CFG/C diffing; `script` Blood SDK + `ui.terminal` console + JSON-RPC/IDAPython/MCP bridge + opt-in AI Assist drawer.
- **M6 — Live Debugger (`dbg`):** GDB RSP + local attach; Registers/Stack/Memory/Threads/Modules/BPs/WPs; CFG trace highlight; live memory snapshot → `.flx`.
- **M7 — `tui_app`, Packaging, 120Hz Stress & Full Visual QA:** `flex tui` (`pkg/tui`); macOS `.app` bundle with 4-appearance `.icon`; Linux/Windows icons; full 120Hz profiling on `big-elf-musl` (`35,941` fns) and `cocos` 20-point visual QA audit.
