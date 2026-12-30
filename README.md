<p align="center">
  <img src="docs/assets/flex-blades.png" alt="FLEX wordmark crafted from brushed-steel snap-off utility-knife blades" width="720">
</p>

<h1 align="center">flex</h1>

<p align="center">
  <strong>Full drop-in replacement for IDA Pro with a native desktop GUI, written in pure Blood.</strong><br>
  Native Metal/Vulkan IDE (<code>flex-gui</code>) · Standalone CLI (<code>flex</code>) · ACID <code>.flx</code> DB · Fear Mode workspaces
</p>

<p align="center">
  <a href="https://azgdo.github.io/flex/"><strong>Website &amp; Interactive Workbench »</strong></a>
  &nbsp;·&nbsp;
  <a href="#desktop-gui-flex-gui">Desktop GUI</a>
  &nbsp;·&nbsp;
  <a href="#quick-start">Quick Start</a>
  &nbsp;·&nbsp;
  <a href="#llm-skill--mcp-server-rea-compatible">LLM Skill &amp; MCP</a>
  &nbsp;·&nbsp;
  <a href="#fear-mode">Fear Mode</a>
  &nbsp;·&nbsp;
  <a href="#cli-reference">CLI Reference</a>
  &nbsp;·&nbsp;
  <a href="#architecture">Architecture</a>
  &nbsp;·&nbsp;
  <a href="https://ko-fi.com/archivesteak">Support</a>
</p>

---

`flex` is a self-contained **full drop-in replacement for IDA Pro** written in **Blood (`0.0.19`)** — combining a native 120Hz desktop IDE (`flex-gui`) and a standalone zero-dependency CLI decompiler (`flex`). Every binary loader, decoder, SSA lifter, region structurer, ACID database, smart patcher, debugger, and GUI renderer lives inside a **24-package acyclic Blood workspace** (`227` `.blood` files, `115,487` lines) with zero Electron or JVM overhead.

<p align="center">
  <img src="docs/assets/gui-workbench-dark.jpg" alt="flex-gui native desktop workbench showing synchronized disassembly, Pseudo-C decompilation, xrefs inspector, and problems dock" width="960">
</p>

### Why `flex`

- **Full IDA Pro drop-in GUI (`flex-gui`)** — Native `blood-ui` app (Metal on macOS, Vulkan/wgpu on Linux) with Hex-Rays keybindings, synchronized Disasm / Sugiyama CFG / Pseudo-C / Fear Blood / Hex, ACID `.flx` databases, 6-arch smart patching, live GDB RSP debugging, FLIRT, BinDiff, and Script/IDC/MCP console.
- **Built for throughput** — Zero-copy `mmap` loading, flat L1D table-driven x86-64 decoding (`2,204` encodings), direct-SSA SoA IR, reusable scratch arenas, and wave-parallel execution (`635×` faster than IDA Pro 9.4 on `sqlite-musl-O2`).
- **Honest semantics** — Unmodeled instructions (`OP_UNKNOWN` / `fear_unknown_mem`), unresolved indirect jumps (`OP_INDIRECT_JUMP`), and traps remain explicit. Nothing fabricates missing logic.
- **Byte-deterministic** — Single-threaded and multi-threaded runs produce byte-identical output (`--jobs 1 == --jobs 10` verified via `cmp`).
- **Compiler-checked refactoring (`--fear`)** — Exports SCC-clustered `.blood` workspaces so humans and automated tooling can refactor real binaries with `blood check` acting as a live type oracle.

---

## Desktop GUI (`flex-gui`)

`flex-gui` replaces IDA Pro + Hex-Rays with a calibrated dual-polarity design system (**Surgical Carbon & Vermilion** dark + **Clinical Alabaster & Surgical Crimson** light) and zero-allocation virtualized rendering:

| Capability | Included in `flex-gui` |
| :--- | :--- |
| **IDA Pro Keymap & Sync** | `G`, `X`, `N`, `Y`, `T`, `Space`, `F5`, `Tab`, `;`, `Alt+P`, `Ctrl+K`, fuzzy command palette, and `O(1)` bidirectional `VA ↔ IR ↔ C / Fear ↔ Hex` source-map highlighting. |
| **Interactive CFG Graph** | Sugiyama layout with orthogonal back-edges, block drag, floating zoom HUD, native trackpad pinch-to-zoom, and draggable minimap overview. |
| **6-Arch Smart Patcher** | Pure-Blood mini-assembler & Raw Hex modal for x86-64, x86-32, ARM64, ARM32, RISC-V 64, and MIPS (LE/BE) with one-click NOP / Invert Branch / Force Jump / Force Fallthrough / Ret imm, auto-adapt NOP padding, revert & binary export. |
| **ACID `.flx` Database** | Single-file pure-Blood SQLite 3 (`bsqlite`, WAL mode) persisting renames, comments, structs, enums, operand formats, bookmarks, patches, snapshots, and transactional undo/redo history. |
| **Inspector Suite** | Functions, Strings, Imports, Segments, Xrefs, Local Types, Structures, Enumerations, Stack Frame, Call Graph, Search Results, and Problems dock. |
| **Signatures, Diff & Debug** | FLIRT library signatures, structural BinDiff, GDB RSP remote & local attach debugger (registers, threads, breakpoints), Script / IDC REPL console, TOML config, and JSON-RPC / MCP server. |

<p align="center">
  <img src="docs/assets/gui-cfg-dark.jpg" alt="flex-gui interactive Sugiyama CFG graph with floating zoom HUD and minimap" width="48%">
  &nbsp;
  <img src="docs/assets/gui-patch-dark.jpg" alt="flex-gui Smart Patch Instruction modal with live auto-adapt byte preview" width="48%">
</p>
<p align="center">
  <img src="docs/assets/gui-panels-dark.jpg" alt="flex-gui IDA Pro inspector panels with Segments, Structures, and Script/IDC REPL console" width="48%">
  &nbsp;
  <img src="docs/assets/gui-workbench-light.jpg" alt="flex-gui in Clinical Alabaster light mode" width="48%">
</p>

---

## Quick Start

Requires **Blood `0.0.19+`** (macOS 14+ for `.app` packaging).

```sh
# 1. Build & bundle the native desktop GUI on macOS (outputs dist/flex.app)
packaging/macos/build_app.sh

# Or build flex-gui directly (Metal on macOS, Vulkan/wgpu on Linux)
blood build gui.main --release -o ./flex-gui
./flex-gui target_binary

# 2. Build the standalone zero-GUI CLI (~2.0–3.5 MiB, all 6 architectures + Fear Mode)
blood build cli.main --release --opt 3 --lto full -o ./flex

# 3. Inspect headers, sections, demangled symbols, ObjC, DWARF, and PDB metadata
./flex info target_binary

# 4. Decompile a single function to structured C or Fear Mode Blood
./flex decompile target_binary --function main
./flex decompile target_binary --function main --fear

# 5. Export an entire binary to C or an SCC-clustered Blood workspace
./flex export target_binary --out out.c --single-file --jobs 10
./flex export target_binary --out out_fear --fear --jobs 10 && (cd out_fear && blood check)
```

See [`packaging/README.md`](packaging/README.md) for Linux `.desktop` entry, icon installation, and `.skill` packaging.

---

## LLM Skill & MCP Server (REA-Compatible)

`flex` ships both a standalone **43-tool pure-Blood MCP server (`flex-mcp`)** and a standards-compliant **Agent Skill** ([`.agents/skills/flex/SKILL.md`](.agents/skills/flex/SKILL.md)) designed to work standalone or alongside [**REA (`morluto/rea`)**](https://github.com/morluto/rea):

- **Install the skill directly (Claude Code, Codex, Cursor, Antigravity, Gemini CLI):**
  ```sh
  npx skills add AZGDO/flex
  ```
- **Or build / upload the `.skill` archive (Claude.ai / Claude Desktop / portable distribution):**
  ```sh
  python3 packaging/skill/package_skill.py   # validates & outputs dist/flex.skill
  ```
  Prebuilt `flex.skill` archives are also attached to GitHub Releases.
- **Build & register `flex-mcp` alongside REA:**
  ```sh
  blood build mcp.main --release --opt 3 -o ./flex-mcp
  claude mcp add flex -- /absolute/path/to/flex-mcp
  ```
- **Using with REA:** REA handles outer containers/app layers (Electron/ASAR/JS, Android APKs, Apple bundles, JVM/.NET, UEFI/ESP/ext4 firmware, HAR/pcap/Frida runtime observation), while `flex` acts as the companion native engine (`flex_*` MCP tools or `flex` CLI — not `open_binary(provider_id="flex")`) for fast 7-arch disassembly, SCTL typed C, Fear Mode Blood, 7-arch smart patching, micro-emulation, MBA deobfuscation, VM devirtualization, structural BinDiff, and Cross-ISA Dual-EMU verification (`flex_verify_fn`). See [`.agents/skills/flex/references/rea-integration.md`](.agents/skills/flex/references/rea-integration.md).

---

## Supported Formats & Architectures

| Target | Containers | Disassembly | Decompilation | Fear Mode (`--fear`) |
| :--- | :--- | :---: | :--- | :--- |
| **x86-64** | ELF64, PE32+ | ✓ Intel | Direct SSA → C + SIMD | SCC workspace (`blood check` & `build` clean) |
| **AArch64 (ARM64)** | Mach-O 64 (thin/fat), ELF64 | ✓ ARM64 | Structured C (`ADRP` + locals) | `blood check` & `blood build` clean |
| **x86-32 (IA-32)** | ELF32, PE32 | ✓ Intel | Direct Fear | `blood check` clean (`12/12` tests) |
| **ARM32 (ARMv7-A)** | ELF32 | ✓ ARM32 | Direct Fear | `blood check` clean (`14/14` tests) |
| **RISC-V 64** | ELF64 | ✓ RV64IM + RVC | Direct Fear | `blood check` clean (`12/12` tests) |
| **MIPS32 / MIPS64** | ELF32, ELF64 (LE & BE) | ✓ MIPS | Direct Fear | `blood check` clean (`12/12` tests) |

---

## Fear Mode

Passing `--fear` (or `--lang blood`) emits a valid, self-contained **Blood workspace** (`namespace fear_out`) instead of flat C text, turning reverse engineering into normal type-checked codebase refactoring:

| Generated Artifact | Purpose |
| :--- | :--- |
| `fear_prelude.blood` | Bounds-checked byte-addressed `Mem`, `@overflow(wrap)` scalar & `V256` SIMD helpers, and explicit `fear_unknown*` / `fear_indirect_*` / `fear_trap*` markers. |
| `fear_rodata.blood` | Initializes static `.rodata`, `.data`, `.data.rel.ro`, and relocated vtable slots via `fear_init_mem(mut mem)`. |
| `mod_NNNN.blood` | Tarjan SCC-clustered function modules (keeping mutually recursive cycles together under `25` funcs / `1,400` insns / `48 KB` budgets) with collision-free `f_*` names. |
| `fear_index.tsv` & `fear_strings.tsv` | 14-column bottom-up wave queue (leaves → callers) with SCC ID, xrefs, unknowns, indirects, string refs, and flags. |
| `fear_types.blood` & `fear_classes.tsv` | Recovered demangled symbols, Objective-C classes/ivars, DWARF structs, PDB refs, and stripped-ELF RTTI classes. Matching memory ops receive inline `// field: Owner.name (+0xOFF)` notes. |

**Verified `blood check`-clean targets (`0` errors, `0` warnings):**
`m-musl-O2` *(also `blood build` clean)* · `m-pe-O2.exe` · `lua-musl-O2` · `sqlite-musl-O2` · `cpp-musl-O2` · `test_objc_arm64` *(also `blood build` clean)* · `test_cpp_arm64`

### Sample Output: ARM64 Objective-C (`-[Greeter greet:]`)

```c
// ./flex decompile test_objc_arm64 --function '-[Greeter greet:]'
// -[Greeter greet:] @ 0x100000868 | arch=arm64 | insns=10 | blocks=1
uint64_t f___Greeter_greet__(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
    uint64_t x0 = a0, x1 = a1, x2 = a2;
    uint64_t x8, x9;
    uint64_t local_18, local_10;
    uint32_t local_c;

    local_18 = x0;
    local_10 = x1;
    local_c = x2;
    x8 = local_c;
    x9 = local_18;
    x9 = *(uint32_t *)(x9 + 0x8);
    x0 = (uint32_t)(x8 + x9);
    return x0;
}
```

<details>
<summary>View Fear Mode Blood output (<code>--fear</code>)</summary>

```blood
// ./flex decompile test_objc_arm64 --function '-[Greeter greet:]' --fear
// -[Greeter greet:] @ 0x100000868 | arch=arm64 | insns=10 | blocks=1
pub fn f___Greeter_greet__(mut mem: Mem, a0: u64, a1: u64, a2: u64, a3: u64, a4: u64, a5: u64) -> u64 {
    let __r = Vec.with_capacity<u64>(32u64)
    for _i in 0u64..32u64 { __r.push(0u64) }
    __r[0u64] = a0
    __r[1u64] = a1
    __r[2u64] = a2
    __r[3u64] = a3
    __r[4u64] = a4
    __r[5u64] = a5
    let __fl_a: u64 = 0u64
    let __fl_b: u64 = 0u64
    let __drop: u64 = 0u64
    let __pc: u64 = 4294969448u64
    while true {
        match __pc {
            4294969448u64 => {
                mem.sp = fear_sub(mem.sp, 32u64)
                fear_store_u64(mut mem, fear_add(mem.sp, 24u64), __r[0u64])
                fear_store_u64(mut mem, fear_add(mem.sp, 16u64), __r[1u64])
                fear_store_u32(mut mem, fear_add(mem.sp, 12u64), fear_trunc(__r[2u64], 32u64))
                __r[8u64] = fear_load_u32(mem, fear_add(mem.sp, 12u64))
                __r[9u64] = fear_load_u64(mem, fear_add(mem.sp, 24u64))
                __r[9u64] = fear_load_u32(mem, fear_add(__r[9u64], 8u64))
                __r[0u64] = fear_trunc(fear_add(fear_trunc(__r[8u64], 32u64), fear_trunc(__r[9u64], 32u64)), 32u64)
                mem.sp = fear_add(mem.sp, 32u64)
                return __r[0u64]
            },
            _ => { return __r[0u64] },
        }
    }
    return __r[0u64]
}
```

</details>

---

## Metadata Recovery & Lifting

All parsers and lifters are implemented in pure Blood with zero external tooling:

- **Mach-O 64 & Objective-C** ([`image/macho.blood`](image/macho.blood), [`image/objc.blood`](image/objc.blood)) — Thin & fat universal slices, `LC_FUNCTION_STARTS`, `LC_DATA_IN_CODE`, chained fixups & legacy dyld bind/rebase opcodes, `__objc_classlist`, metaclasses, categories, protocols, classic 24B and arm64 relative small method lists (`0x80000000`), emitting exact `-[Class sel:]` / `+[Class sel:]` names.
- **DWARF v2–v5** ([`image/dwarf.blood`](image/dwarf.blood)) — Parses ELF `.debug_*` and Mach-O `__debug_*`, including v5 `DW_FORM_strx*` and `DW_FORM_addrx*`, recovering subprograms, structs, unions, enums, and member byte offsets.
- **Microsoft PDB MSF 7.00** ([`image/pdb.blood`](image/pdb.blood)) — Multi-block MSF stream reassembly, CodeView GUID verification, TPI type records (`LF_CLASS`/`LF_STRUCTURE`/`LF_FIELDLIST`/`LF_MEMBER`), DBI, and symbol streams (`S_PUB32`, `S_GPROC32`/`S_LPROC32`, `S_UDT`).
- **Demangling & Symbol Recovery** ([`image/demangle.blood`](image/demangle.blood), [`cli/`](cli/)) — Itanium C++ (`_Z`/`__Z`, templates, ctors/dtors, clone suffixes), Rust legacy (`_ZN...E`, hash strip, `$LT$`/`$GT$`) & v0 (`_R...`), and MSVC (`?...`) demangling fed directly into `info`, `functions`, and `fear_types.blood`.
- **Struct-Field Offset Folding** ([`emit/fear_fold.blood`](emit/fear_fold.blood)) — Automatically annotates `fear_load_*` / `fear_store_*` operations matching recovered DWARF/ObjC struct offsets with inline `// field: Owner.name (+0xOFF)` comments.

---

## Freestanding Kernel & Native Ring-0 Mode (`--kernel`, `--native-x64`)

In addition to user-mode Fear Mode, `flex` emits **zero-`std` freestanding Blood kernels** and **KASLR-safe native MS-x64 Ring-0 drop-in PE32+ payloads** designed for Windows kernel recompilation ([`PROJECTNORTH`](https://github.com/AZGDO/PROJECTNORTH)):

- **`--kernel`** (`cli/fear_slice.blood`, `cli/fear_cluster.blood`, `emit/kernel_prelude/`): BFS dependency slicing with `--export-closure` + `--roots` / `--roots-file` (supporting hex VAs, `sub_<hex>`, and `<alias>=<va>` union mode), zero post-patches, balanced dispatch, CI-sorted `g_fear_exports_table[]` + strictly ascending real PE ordinal `g_fear_ordinals_table[]`, and freestanding pure-integer IEEE-754 conversions (incl. `2^-150` RNE subnormal rounding) + FXSAVE/XSAVE + SMP atomics/fences.
- **`--native-x64`** (`cli/fear_native.blood`, `emit/fear_prelude_native.blood`, `emit/fear.blood`):
  - **Direct hardware `CR3` loads/stores** via `flex_native_load/store_u*` (zero software window table), **KASLR `fear_img_va(rva)`** via `flex_native_image_base()`, **stack-local re-entrant frames** (`flex_native_frame_top(mut kframe)` with tight per-entry sizing and scalarized `vN`/`w1_N` locals — reducing peak stacks from `73.4 KB` to `<1 KB` and `Mem` from `656 B` to `280 B`), **bidirectional `Hal.native_call_x64`** bridging `.sys` callbacks and unreplaced functions, and **SMP-safe `Hal.native_cmpxchg16b_out`**.
  - **Automatic `safe` vs `raw_asm` classifier** emitting 8-column `fear_native_manifest.tsv` (`rva`, `size`, `name`, `export_sym`, `native_sym`, `safe`, `reason`, `preserve_rax`) guarding banned sections (`KVASCODE`/`KSCP`/`MINIEX`/`fothk`), `size<5`, `.reloc`/DVRT first-5 & `dvrt_va_in_body` (`3,208` sites), `seh_handler` (`.xdata` `EHANDLER`/`UHANDLER`/`CHAININFO`), `pdata_interior`, `reads_retaddr`, `stack_args>8`, `raw_priv`/`invpcid`/`vmfunc`/`pushfq`/`popfq`, `calls_custom_abi`, `large_var_bank`, `kframe_overflow`, and strict `/LTCG` `preserve_rax` leaves.
  - **Auto Win11 24H2 DVRT Symbol 7 function overrides & `INIT` rodata** (`image/pe.blood`, `image/image.blood`), overlapping-slot stack DSE interval sweep (`opt/stack.blood`), and overlapping wide `OP_STORE(OP_LOAD)` qword staging (`emit/fear.blood`).

**Verified on real Windows 11 26100.9457 `ntoskrnl.exe` (`35,112` functions):**
- `95/95` jump tables proven (`0` unproven), `0` `fear_unknown_mem`, `9,649` SMP atomics & fences (`3,422` `rmw`, `2,358` `cmpxchg`, `1,650` `bt`, `1,356` `xadd`, `632` `xchg`, `216` `mfence/sfence/lfence`, `15` `cmpxchg16b`), `28,584` outgoing call-SP sites preserved.
- `--native-x64` export closure (`18,695` funcs, `13,297` `safe=1`): `blood check .` clean, **1,259 live Blood-recompiled functions** (incl. `RtlCopyMemory` + `KeZeroPages` with native `.bpdata`/`.bthnk` SEH unwinding) booted unmodified **Windows 11 26H2 straight to Desktop on AMD Ryzen 7 KVM**.
- Full `35,112`-function host-mode `ntoskrnl.exe` boot reached `HalInitSystem(0)` (22/22 callbacks), `MiInitNucleus (0x0)`, `c5bea0(0) = 0x1`, live `ExAllocatePool2`, `Ob`/`Se`/`Ps`/`Pp`/`CmInitSystem0` (`halted=0`).
- **Cross-platform test parity (uncached `BLOOD_NO_VERDICT_CACHE=1`):** macOS arm64 **`238/238`** + `emit/kernel_prelude` **`ok: check`, `3/3`**; native Linux x86-64 (`--release`) **`238/238`** (incl. portable synthetic ELF64/PE32+/Mach-O/ObjC/DWARF `image` suite) + **`ok: check`, `3/3`**.

---

## CLI Reference

| Command | Description |
| :--- | :--- |
| `flex info FILE` | Inspect container headers, sections, symbols, demangled counts, ObjC, DWARF, and PDB references. |
| `flex functions FILE [--name SUBSTR] [--json]` | List discovered functions as exact TSV or JSON. |
| `flex disasm FILE (--function NAME \| --address 0xVA) [--jobs N]` | Disassemble one function by raw/demangled name or virtual address. |
| `flex decompile FILE (--function NAME \| --address 0xVA) [OPTIONS]` | Decompile one function to C (default) or Fear Mode Blood (`--fear` / `--lang blood`). |
| `flex export FILE --out OUT [OPTIONS]` | Export a full binary to C (`--single-file`) or an SCC-clustered Fear Mode Blood workspace (`--fear`). |
| `flex bench FILE [--jobs N] [--repeat N] [--json]` | Run in-process per-phase benchmarks with optional JSON output. |

**Common flags:** `--fear` · `--lang c|blood` · `--single-file` · `--addresses` · `--symbols PATH` *(TSV sidecar: `va\tname[\tfile[\tline]]`)* · `--jobs N` · `--json`

**Exit codes:** `0` ok · `1` runtime/IO error · `2` invalid usage or input.

---

## Architecture

`flex` is organized as a **24-package acyclic Blood workspace** (`227` `.blood` files, `115,487` lines) split cleanly into a **15-package zero-GUI decompiler core** (see [`ARCHITECTURE.md`](ARCHITECTURE.md)) and a **9-package interactive IDE & GUI stack** (see [`docs/GUI_ARCHITECTURE_PLAN.md`](docs/GUI_ARCHITECTURE_PLAN.md)):

```text
core ─────────┬──► ir ─────────┬──► lift ──► opt ──┐
              │                │                    │
              ├──► x86 ────────┤                    │
              ├──► x86_32 ─────┤                    ├──► cli (flex)
              ├──► arm64 ──────┤                    │
              ├──► arm32 ──────┤                    │
              ├──► riscv64 ────┤                    │
              ├──► mips ───────┤                    │
              │                ├──► structure ──► emit
image ────────┴────────────────┴──► discover ───────┘
                                        │
        types · xrefs · db (.flx) ──────┴──► session (+ patch_asm)
                                                │
                  sig (FLIRT/BinDiff) · dbg · script (REPL/MCP)
                                                │
                                           workbench
                                               │
                                         gui (flex-gui)
```

<details>
<summary>Interactive IDE stack breakdown (9 packages · 82 files · 41,136 lines)</summary>

| Package | Files / Lines | Responsibility |
| :--- | ---: | :--- |
| [`types`](types/) | 5 · 1,514 | Mutable local types, C parser, structs, enums, and DWARF/PDB hydration |
| [`xrefs`](xrefs/) | 3 · 517 | Code, data, string, and vtable cross-reference graph index |
| [`db`](db/) | 5 · 1,123 | ACID `.flx` database on pure-Blood SQLite 3 (WAL) with undo/redo journals |
| [`session`](session/) | 10 · 7,732 | Interactive engine, Fear oracle, raw loader, and 6-arch smart patch assembler |
| [`sig`](sig/) | 7 · 2,088 | FLIRT signature matching and structural function BinDiff engine |
| [`dbg`](dbg/) | 8 · 2,120 | GDB RSP remote debugger, local attach, registers, threads, and breakpoints |
| [`script`](script/) | 8 · 1,831 | REPL SDK, TOML config, JSON-RPC, and MCP automation bridge |
| [`workbench`](workbench/) | 11 · 6,510 | Dock layout, Sugiyama CFG router, nav history, and IDA Pro keymap |
| [`gui`](gui/) | 25 · 17,701 | Native `flex-gui` (`blood-ui`, Metal/Vulkan), menus, patch modal, and macOS bridge |

</details>

<details>
<summary>Decompiler core breakdown (15 packages)</summary>

| Package | Dependencies | Responsibility |
| :--- | :--- | :--- |
| [`core`](core/) | *(none)* | IDs, `Va`, `ListRef`, `RegSet` (256-bit), `BitSet`, `Worklist`, `U64Map` (`FxHash`), zero-alloc `Bytes` formatters, frozen `Insn` & `FuncGraph` |
| [`image`](image/) | *(none)* | Zero-copy ELF64/32, PE32+/32, Mach-O 64 (thin/fat), ObjC, DWARF v2–v5, PDB MSF 7.00, C++/Rust/MSVC demangler |
| [`ir`](ir/) | `core` | SoA SSA `Function`, `AbiDesc` (SysV/Win64/Darwin), compact `Summary`, reusable `Cfg` & `DomTree` |
| [`x86`](x86/) | `core` | Flat L1D table-driven x86-64 decoder (`2,204` encodings) + Intel formatter |
| [`arm64`](arm64/) | `core` | AArch64 decoder, formatter, Fear Mode Blood emitter, structured C emitter (`ADRP` & stack-slot folding) |
| [`x86_32`](x86_32/), [`arm32`](arm32/), [`riscv64`](riscv64/), [`mips`](mips/) | `core` | Standalone decoders, formatters, and direct Fear Mode Blood emitters for IA-32, ARMv7-A, RV64IM/RVC, and MIPS32/64 |
| [`discover`](discover/) | `core`, `image`, `x86` | Parallel `PoolTasks` function discovery (`ImgSnap`), settle loop, jump tables, noreturn fixpoint, gap scan |
| [`lift`](lift/) | `core`, `ir`, `x86` | Direct x86-64 → SoA SSA lifting, flag liveness & fusion, epoch GVN, Braun block params, packed SIMD vector lifting |
| [`opt`](opt/) | `core`, `ir` | `@overflow(wrap)` bitwidth-exact evaluation, cascading DCE, `dirty_slots` stack promotion, bottom-up `Summary` |
| [`structure`](structure/) | `core`, `ir` | LoopForest, `Regions` (`If`/`Switch`/`Loop`), Lengauer–Tarjan dominators, verifier + flat fallback |
| [`emit`](emit/) | `core`, `ir`, `structure` | Zero-AST streaming C & Fear Mode Blood emitters, `fear_prelude.blood`, `fear_fold.blood` field-offset annotator |
| [`cli`](cli/) | *(all)* | Tarjan SCC wave scheduler, coarse `PoolTasks`, Fear cluster/index/rodata generators, RTTI recovery, `--symbols` sidecar, CLI |

</details>

---

## Performance & Verification

Measured on **Apple M1 Max** (10 cores, 32 GiB, macOS arm64):

| Fixture | Functions | 10T Export | Peak RSS | IDA Pro 9.4 (M1 Max) |
| :--- | ---: | ---: | ---: | ---: |
| `m-musl-O2` | 103 | **32.7 ms** | 10 MB | 2.68 s (`119 MB`) |
| `lua-musl-O2` | 1,028 | **90.9 ms** | 27 MB | 20.43 s (`197 MB`) |
| `sqlite-musl-O2` | 1,999 | **207.7 ms** | 91 MB | 131.88 s (`540 MB`) |
| `big-elf-musl` *(in-process)* | 35,941 | **1.23 s** | 583 MB | — |

- **Decoder accuracy:** `0` length, flow, flag, target, or format errors across **8,059,911** real x86-64 instructions cross-checked against `iced-x86 1.22.0` (`17.3 ns/insn` bench, `27 ns/insn` real `.text`).
- **Image loader & discovery parity:** **16/16** ELF64/PE32+ loader fixtures byte-exact (`sqlite-musl-O2` loads in `0.261 ms`); **89,746 / 89,830** (`99.91%`) function address matches.
- **Determinism (`1T == 10T`):** Byte-exact `cmp` verified on C exports up to `big-elf-musl` (`189,634,577 B`) and on Fear Mode workspaces (`m-musl-O2`, `lua-musl-O2`).
- **Unit suites:** Passing across `structure` (`62/62`), `emit` (`14/14` + `7/7` fold), `image` (`131/131` + Mach-O/ObjC/DWARF/demangle/PDB/dyld_info + `8/8` multi-arch), `arm64` (`12/12`), `arm32` (`14/14`), `riscv64` (`12/12`), `mips` (`12/12`), and `x86_32` (`12/12`).

Explore all 16 fixtures, Peak RSS, in-process timings, and optional `IDA Pro 9.4` / published `Ghidra 12.2` comparisons on the **[interactive website](https://azgdo.github.io/flex/#benchmarks)**.

---

## License

Third-party target binaries used in local verification (`SQLite`, `Lua`, `zlib`/`minigzip`) remain subject to their respective licenses.
