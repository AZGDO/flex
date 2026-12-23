<p align="center">
  <img src="assets/flex-blades.png" alt="FLEX spelled out in brushed-steel snap-off stationery-knife blades" width="840">
</p>

<h1 align="center">flex</h1>

<p align="center">
  <strong>Static x86-64 ELF64 &amp; PE32+ decompiler written in Blood.</strong><br>
  1.61 MiB native binary · Direct-SSA lifting · Zero-AST C streaming · Byte-deterministic across thread counts
</p>

<p align="center">
  <a href="https://azgdo.github.io/flex/"><strong>Live Benchmarks &amp; Site »</strong></a> ·
  <a href="#ida-pro-94--ghidra-122-benchmarks">IDA &amp; Ghidra Benchmarks</a> ·
  <a href="#architecture">Architecture</a> ·
  <a href="#accuracy-verification">Accuracy</a> ·
  <a href="#fear-mode-roadmap">Fear Mode</a>
</p>

---

## Overview

`flex` is a high-speed static decompiler for **x86-64 ELF64 and PE32+ (Win64)** binaries written in **Blood (`0.0.19`)**, engineered for minimal memory footprint, zero steady-state heap allocation on hot paths, and whole-program throughput hundreds of times faster than traditional interactive decompilers.

Rather than wrapping external disassembler or parsing libraries, `flex` ships a self-contained **10-package acyclic Blood workspace** compiling down to a single **1.61 MiB** native executable (`1,690,049 B`, `blood build cli.main --release --opt 3 --lto full`). It started as a Blood rewrite of [fast-decomp](https://github.com/DimitriFourny/fast-decomp), which is also used as the accuracy golden reference.

> **Repository scope note:** This repository hosts the published GitHub Pages site (`index.html`, `styles.css`, `app.js`, assets) and technical documentation/benchmark record.

---

## Key Measured Results (vs IDA Pro 9.4 & Ghidra 12.2)

- **`635×`–`700×` faster than `IDA Pro 9.4` (Hex-Rays headless)** on SQLite ELF (`207.7 ms` vs `131.88 s`) and SQLite PE (`185.7 ms` vs `129.94 s`) on the exact same Apple M1 Max, with **`5.9×`–`6.8×` less peak RSS**.
- **`225×` faster than `IDA Pro 9.4`** on Lua ELF (`90.9 ms` vs `20.43 s`, **`7.3×` less RAM**) and **`82×` faster** on `m-musl-O2` (`32.7 ms` vs `2.68 s`, **`11.9×` less RAM**).
- **`398×`–`1,362×` faster than published `Ghidra 12.2`** headless baselines on Lua ELF (`90.9 ms` vs `36.2 s`), SQLite ELF (`207.7 ms` vs `94.3 s`), and SQLite PE (`185.7 ms` vs `253.0 s`), using **`21×`–`63×` less memory** *(cross-host reference from `fast-decomp/docs/BENCHMARK.md`, 6-core Linux VM)*.
- **Whole-binary scale:** decompiles **`big-elf-musl`** (`35,941` functions, `12.5 MB` code, `3.23M` instructions) in **`1.23 s`** in-process (`799.5 ms` decompile phase) and **`5.78 s`** single-threaded export.
- **Tiny footprint:** `1.61 MiB` native binary; **`7–103 MB` peak RSS** across all 14 standard ELF/PE binaries (`m-pe` `7 MB`, `lua` `26–27 MB`, `sqlite-O2` `91 MB`).

---

## IDA Pro 9.4 & Ghidra 12.2 Benchmarks

### Test Environment & Provenance

| Tool | Version / Mode | Host | Measurement Method |
| --- | --- | --- | --- |
| **`flex`** | `17c9571` (`--release --opt 3 --lto full`, `1.61 MiB`) | Apple M1 Max (10c, 32 GiB, macOS arm64) | Uncontended warm median of 5 (`export --single-file`) |
| **`IDA Pro 9.4`** | Hex-Rays headless (`idat -B -S`) | Apple M1 Max (10c, 32 GiB, macOS arm64) | `/usr/bin/time -l` full process wall time & peak RSS; every `idautils.Functions()` entry decompiled |
| **`Ghidra 12.2`**\* | `ghidra_12.2_PUBLIC_20261016` (JDK 25, 8 GB cap) | **6-core x86-64 Linux VM, 11 GB** | Published headless import + auto-analysis + decompile-all (`fast-decomp/docs/BENCHMARK.md`, 2026-11-24) |

\* *Ghidra 12.2 numbers are published cross-host baselines rather than M1 Max runs.*

### 1. Head-to-Head: `flex` vs `IDA Pro 9.4` (Hex-Rays) vs `Ghidra 12.2`*

| Fixture | Format | `flex` (10T export) | `flex` (1T export) | `IDA Pro 9.4` (M1 Max) | Speedup vs IDA | Memory vs IDA | `Ghidra 12.2`* (Linux 6c VM) | Speedup vs Ghidra* |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m-musl-O2` (103 fn) | ELF64 | **32.7 ms** (10 MB) | **34.0 ms** | `2.678 s` (`118.5 MB`) | **81.9×** | **11.9× less** | — | — |
| `lua-musl-O2` (1,028 fn) | ELF64 | **90.9 ms** (27 MB) | **126.0 ms** | `20.426 s` (`197.3 MB`) | **224.7×** | **7.3× less** | `36.2 s` (`1.7 GB`) | **398×** |
| `sqlite-musl-O2` (1,999 fn) | ELF64 | **207.7 ms** (91 MB) | **399.8 ms** | `131.879 s` (`539.6 MB`) | **634.9×** | **5.9× less** | `94.3 s` (`1.9 GB`) | **454×** |
| `sqlite-pe-O2.exe` (1,751 fn) | PE32+ | **185.7 ms** (85 MB) | **361.6 ms** | `129.940 s` (`579.5 MB`) | **699.7×** | **6.8× less** | `253.0 s` (`5.0 GB`) | **1,362×** |

### 2. Where `IDA Pro 9.4` Spends Its Time vs `flex`

On every non-trivial binary, Hex-Rays single-threaded decompilation dominates `IDA Pro 9.4` wall time (`96%` of SQLite runtime):

| Fixture | IDA Analysis | IDA Hex-Rays Decompile | IDA Functions / Failed | IDA Output | `flex` In-Process Total (10T) | `flex` Discovery | `flex` Functions Phase |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m-musl-O2` | `82.5 ms` | `1.33 s` | `101 / 0` | `91.8 KB` | **8.0 ms** | `1.5 ms` | `6.3 ms` |
| `lua-musl-O2` | `2.19 s` | `16.47 s` | `981 / 0` | `1.18 MB` | **62.3 ms** | `15.7 ms` | `46.3 ms` |
| `sqlite-musl-O2` | `4.00 s` | `126.00 s` | `1,831 / 0` | `5.11 MB` | **168.3 ms** | `36.7 ms` | `131.2 ms` |
| `sqlite-pe-O2.exe` | `4.10 s` | `123.46 s` | `1,783 / 0` | `4.96 MB` | **147.4 ms** | `24.3 ms` | `122.5 ms` |

### 3. Where IDA Pro & Ghidra Are Ahead Today

To keep the comparison honest:
- **Interactive workbench & ecosystems:** IDA Pro and Ghidra have full GUIs, debuggers, scripting/plugin ecosystems, dozens of CPU architectures, mature FLIRT/FIDB library signature databases, and rich interactive type/struct editors.
- **Output conciseness & type recovery:** Both produce shorter, more idiomatic C (folding struct offsets like `p->nChar`, recovering more `void` signatures, and demangling C++ symbols).
- **Large-binary memory & threading:** `flex` currently scales `1.61×` on 10 cores in `export --single-file` (vs much tighter scaling in-process) due to serial discovery sections and `PoolTasks` / `Fs.write` spikes on 36k+ function binaries.

### 4. `flex` Scaling Across All 16 x86-64 Fixtures (M1 Max, Uncontended)

| Fixture | Format | Funcs | `flex` 10T export | `flex` 1T export | Peak RSS |
| --- | --- | ---: | ---: | ---: | ---: |
| `m-musl-O0` | ELF64 | 100 | `31.9 ms` | `32.9 ms` | `10 MB` |
| `m-musl-O2` | ELF64 | 103 | `32.7 ms` | `34.0 ms` | `10 MB` |
| `m-musl-O2-stripped` | ELF64 | 99 | `32.7 ms` | `33.0 ms` | `10 MB` |
| `m-pe-O2.exe` | PE32+ | 111 | `27.7 ms` | `28.1 ms` | `7 MB` |
| `minigzip-musl-O2` | ELF64 | 285 | `54.1 ms` | `61.7 ms` | `15 MB` |
| `lua-musl-O2` | ELF64 | 1,028 | `90.9 ms` | `126.0 ms` | `27 MB` |
| `lua-pe-O2.exe` | PE32+ | 919 | `90.2 ms` | `115.3 ms` | `26 MB` |
| `cpp-musl-O2` | ELF64 | 1,068 | `79.4 ms` | `92.5 ms` | `22 MB` |
| `sqlite-musl-Os` | ELF64 | 2,262 | `146.6 ms` | `290.0 ms` | `63 MB` |
| `sqlite-musl-O2` | ELF64 | 1,999 | `207.7 ms` | `399.8 ms` | `91 MB` |
| `sqlite-musl-O2-stripped` | ELF64 | 1,986 | `212.8 ms` | `406.6 ms` | `87 MB` |
| `sqlite-musl-O3` | ELF64 | 1,898 | `244.6 ms` | `499.2 ms` | `103 MB` |
| `sqlite-musl-O0` | ELF64 | 3,040 | `152.7 ms` | `323.3 ms` | `67 MB` |
| `sqlite-pe-O2.exe` | PE32+ | 1,751 | `185.7 ms` | `361.6 ms` | `85 MB` |
| `big-elf-musl` | ELF64 | 35,941 | `4,682.7 ms` (`1,231.5 ms` inproc) | `5,776.0 ms` | `583 MB` |
| `big-pe-mingw.exe` | PE32+ | 37,240 | `2,378.4 ms` | `5,313.7 ms` | `561 MB` |

*(For reference against the original Rust implementation `fast-decomp bench-max @ b64727a` on the same M1 Max: `flex` is **2.58× faster** single-threaded across all 16 fixtures — `13.89 s` vs `35.85 s` — uses **1.96× less RSS** on the 14 standard fixtures, and is **1.71× faster** in-process on `big-elf-musl`.)*

---

## Architecture

### Package Layout & Acyclic Dependency DAG

```text
core ─────────┬──► ir ─────────┬──► lift ──► opt ──┐
              │                │                    ├──► cli (flex)
              ├──► x86 ────────┤                    │
              │                ├──► structure ──► emit
image ────────┴────────────────┴──► discover ───────┘
```

| Package | Deps | Responsibility | Verified Result |
| --- | --- | --- | --- |
| `core` | *(none)* | IDs, `Va`, `ListRef`, `RegSet` (256-bit), `BitSet`, `Worklist`, `U64Map` (`FxHash`), zero-alloc `Bytes` formatters, `Diagnostic`, frozen `Insn` & `FuncGraph` | Truncate-and-zero `BitSet.reset` (no oversized memset) |
| `image` | *(none)* | Zero-copy `mmap_ro_os` loader for ELF64 & PE32+ (sections, symbols, imports/exports, PLT/IAT stubs, relocations, `.eh_frame`, `.pdata`, MSVC EH funclets) | **16/16 byte-exact** vs golden dumps (288k+ lines); `0.261 ms` on SQLite ELF |
| `x86` | `core` | Flat L1D table-driven x86-64 decoder (Legacy + VEX2/VEX3 + x87, **2,204** encodings, **2,159** deduped templates) + Intel-syntax formatter | **0 errors** across **8,059,911** real insns vs `iced-x86 1.22.0`; **17.3 ns/insn** bench / **27 ns/insn** real `.text` |
| `ir` | `core` | SoA SSA `Function` (`inst_*`, `blk_*`, `edge_*`, `pool`, `site_*`), `AbiDesc` (SysV/Win64), compact `Summary`, reusable `Cfg` & `DomTree` | Reused per worker via `clear()` |
| `discover` | `core, image, x86` | Parallel `PoolTasks` function discovery (`ImgSnap`), settle loop (fragments, shared code, noreturn fixpoint), jump tables, pointer candidates, gap scan | **100% exact** on 6 fixtures; `big-elf` `10,980 ms → 426 ms` |
| `lift` | `core, ir, x86` | Direct x86 → SoA SSA lifting (no `GET_REG`/`SET_REG` form), backward flag liveness & fusion, epoch-cleared GVN + inline folding, Braun-style `pending_params`/`finalize_params`, jump-table `OP_SWITCH` | **56.1 ns/insn** microbench; **243–255 ns/insn** 1T on SQLite/`big-elf` |
| `opt` | `core, ir` | `@overflow(wrap)` bitwidth-exact `eval_*`, single-pass cascading DCE, `dirty_slots` stack slot promotion, SP balance, bottom-up callee `Summary` | Eliminated `O(B × S)` memset & redundant full-round re-runs |
| `structure` | `core, ir` | LoopForest, Regions (`If`/`Switch`/`Loop`), Lengauer–Tarjan `DomTree`, `verify_regions_with` + flat fallback (`MAX_COND_DEPTH=24`, `DEFAULT_MAX_DEPTH=96`) | **62/62 tests pass**, **0 heap allocs** steady-state; **91–103 ns/block** |
| `emit` | `core, ir, structure` | Direct streaming C emitter into reusable `std.bytes.Bytes` (zero AST), inline depth 12 + barrier epochs, parallel-copy sequentializer, `fd_prelude.h` | **14/14 tests pass**, **0 steady-state allocs**, **IPC 6.00** |
| `cli` | *(all)* | Iterative Tarjan SCC + bottom-up wave scheduler, coarse `n_buckets` `PoolTasks` parallelism, deterministic `1T == 10T` wave snapshots | Byte-identical `1T == 10T` verified up to `189,634,577 B` |

### Frozen Core Contracts

- **`core.Insn`** — Flat `Copy` decoded instruction produced **once** by `x86` and shared by `discover` and `lift` (`va`, `target`, `reg_reads`/`reg_writes` 64-bit root masks covering GPR/flags/XMM/YMMH/MXCSR/FS/GS/x87/AVX-512, `op`, `flags`, `flow`, `len`, `cc`, `flag_reads/writes/undef`, `vec_bits`, `ops[4]`).
- **`core.FuncGraph`** — Sorted `FgBlockData[]`, `FgEdge[]`, `CallSite[]`, `JumpTable[]`, `table_targets`, optional retained `insns`.
- **`ir.Function`** — SoA SSA IR using block parameters (no phi nodes) with `inst_*`, `blk_*`, `edge_*`, shared `pool`, and `site_*` (`core.RegSet` R/W/clobber sets).
- **`ir.Summary`** — Compact `Copy` interprocedural summary committed bottom-up at wave end (`reads/writes/clobbers`, `noreturn`, `balanced`, `variadic`, `stack_bytes`, `param_mask/likely`, `ret_*`).
- **`structure.Regions`** — Verified region tree with automatic flat fallback on error.

### Blood-Specific Hot-Path Optimizations (`sample` + `llvm-objdump`)

- Replaced `for i in 0..n { v[i] = val }` reset loops with `v.slice_mut(0, keep)` so LLVM hoists Blood's static-buffer `cbz cap, grow_helper` guard out of inner loops.
- Annotated hash, decoder, `eval`, and index arithmetic loops with `@overflow(wrap)` to eliminate release-mode overflow trap checks.
- Truncated reusable `BitSet` / `Vec` buffers and zeroed only `0..min(needed, len)` (plus `dirty_slots` tracking in `opt/stack.blood`) — eliminating a `_platform_memset` hotspot that originally consumed **21.7% of all CPU**.
- Replaced an `O(blocks²)` linear `local` scan in `discover/driver.blood` `gap_stage` with `exp.overlay` + monotonic range cursors (`10,980 ms → 426 ms` on `big-elf-musl`).
- Switched from singleton large-function chunks to coarse `n_buckets` round-robin buckets (avoiding ~3,500 redundant `Worker.new()` calls) and pre-sized output buffers to `64 B/insn`.

---

## Accuracy Verification

Verified with **zero skipped functions** and **no caching**:

- **`image`:** **16/16 byte-exact** dumps (0 diffs across 288k+ lines).
- **`x86`:** **8,059,911 real instructions** cross-checked vs `iced-x86 1.22.0` (**0** length/flow/flag/target/format errors; **686/686** unique fixture opcodes covered).
- **`functions`:** **89,746 / 89,830** address matches (**99.91%**), **3/16 byte-exact TSV**, **3/16 100% addr & core-4 match**, **0** size/insn/name/flag diffs on matched functions across all 13 ELF fixtures.
- **`disasm`:** **6/14 byte-exact** (`m-musl-O0/O2/O2-str`, `m-pe`, `lua-pe`, `sqlite-pe`); remaining 8 ELF fixtures hit **99.4%–99.95% line match**, **0 errors**.
- **Structural C score** (14 core fixtures, C-body only — mean of `calls`, `consts`, `refs`, `cfg` similarity per VA vs reference golden):
  - `sqlite-musl-O0`: **84.5%** (`calls 99.4%`, `cfg 95.2%`)
  - `sqlite-musl-Os`: **84.1%** (`calls 94.6%`, `cfg 95.3%`)
  - `m-musl-O2`: **82.6%** (`calls 95.9%`, `cfg 96.3%`)
  - `lua-musl-O2`: **82.3%** (`calls 96.1%`, `cfg 95.0%`)
  - `m-musl-O0`: **81.9%** (`calls 95.7%`, `cfg 97.7%`)
  - `sqlite-musl-O2`: **81.1%** (`calls 92.2%`, `cfg 93.6%`)
  - `sqlite-musl-O2-stripped`: **77.8%** (`calls 99.7%`, `cfg 93.5%`)
  - `lua-pe-O2.exe`: **80.1%** (`cfg 93.6%`)
- **Determinism (`1T == 10T`, byte-exact `cmp`):** PASS on `m-musl-O2` (`215,226 B`), `sqlite-musl-O2` (`14,071,307 B`), `sqlite-pe-O2.exe` (`11,936,583 B`), and `big-elf-musl` (`189,634,577 B`).

---

## CLI & Reproduction

```sh
# Build flex (Blood 0.0.19+)
blood build cli.main --release --opt 3 --lto full -o ./flex

# List functions / disassemble / decompile / export / benchmark
./flex functions sqlite-musl-O2 [--name SUBSTR] [--json]
./flex disasm m-musl-O2 --address 0x400650
./flex decompile m-musl-O2 --function list_sum
./flex export sqlite-musl-O2 --out out.c --single-file --jobs 10
./flex bench big-elf-musl --json --repeat 5

# Reproduce IDA Pro 9.4 Hex-Rays headless baseline (macOS)
/usr/bin/time -l "/Applications/IDA Professional 9.4.app/Contents/MacOS/idat" \
  -B -S"ida_bench.py out.ida.c" BINARY
```

---

## Fear Mode (Roadmap)

**Fear Mode (`--fear` / `--lang blood`)** is a planned backend layered onto `flex`'s existing `lower` + `structure.Regions` pipeline:

1. **`blood check`-clean output:** Emit a valid Blood workspace backed by `fear_prelude.blood` (flat `Mem` struct, `@overflow(wrap)` ops, explicit `fear.unknown(...)` / `fear.trap()`) so the compiler acts as a refactoring oracle.
2. **SCC-clustered modules:** Split binaries along Tarjan SCCs + shared `.rodata` strings and globals into small `.blood` files suited to human or AI-agent context windows.
3. **Bottom-up refactoring queue (`fear_index.tsv`):** Export `flex`'s topological wave ordering (leaves → callers, xrefs, string refs, `unknown` counts) so renaming propagates naturally upward.

---

## Upstream & License

Originates as a Blood rewrite of [DimitriFourny/fast-decomp](https://github.com/DimitriFourny/fast-decomp) (MIT). Third-party benchmark tools (`IDA Pro 9.4`, `Ghidra 12.2`) and target binaries (`SQLite`, `Lua`, `zlib`/`minigzip`) remain subject to their respective licenses.
