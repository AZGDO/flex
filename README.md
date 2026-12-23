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
  <a href="#benchmarks">Benchmarks</a> ·
  <a href="#architecture">Architecture</a> ·
  <a href="#accuracy-verification">Accuracy</a> ·
  <a href="#fear-mode-roadmap">Fear Mode</a>
</p>

---

## Overview

`flex` is a ground-up rewrite of [fast-decomp](https://github.com/DimitriFourny/fast-decomp) (Rust) in **Blood (`0.0.19`)**, engineered for minimal memory footprint, zero steady-state heap allocation on hot paths, and single-pass static decompilation of whole x86-64 ELF64 and PE32+ (Win64) binaries.

Rather than wrapping external disassembler/parsing libraries (`iced-x86`, `gimli`, `memmap2`, `rayon`), `flex` ships a self-contained **10-package acyclic Blood workspace** compiling down to a single **1.61 MiB** native binary (`10.09×` smaller than `fast-decomp`'s `16.26 MiB` Rust `bench-max` fat-LTO build).

> **Repository scope note:** This repository hosts the published GitHub Pages site (`index.html`, `styles.css`, `app.js`, assets) and technical documentation/benchmark record.

---

## Key Measured Results (at a Glance)

All same-host measurements ran uncontended on **Apple M1 Max (10 cores: 8P + 2E, 32 GiB RAM, macOS arm64)**:

- **`635×`–`700×` faster than `IDA Pro 9.4` (Hex-Rays headless)** on SQLite ELF (`207.7 ms` vs `131.88 s`) and SQLite PE (`185.7 ms` vs `129.94 s`), with **`5.9×`–`6.8×` less peak RSS**.
- **`225×` faster than `IDA Pro 9.4`** on Lua ELF (`90.9 ms` vs `20.43 s`, `7.3×` less RSS) and **`82×` faster** on `m-musl-O2` (`32.7 ms` vs `2.68 s`, `11.9×` less RSS).
- **`2.58×` faster single-threaded (`--jobs 1`) than `fast-decomp bench-max`** across all 16 fixtures (`13.89 s` vs `35.85 s`), winning every medium/large fixture by **`1.52×`–`2.93×`**.
- **`1.07×`–`1.71×` faster on 10T in-process null-sink** on `m-musl-O2`, `lua-*`, `sqlite-musl-O2`, and `big-elf-musl` (`functions` stage **`2.32×` faster** on `big-elf-musl`: `799.5 ms` vs `1,855.4 ms`).
- **`~2×`–`2.7×` lower peak RSS** than `fast-decomp` across all 14 standard fixtures (`623 MB` vs `1,224 MB` summed).
- **`10.09×` smaller binary:** `1,690,049 B` (`1.61 MiB`, `blood build --release --opt 3 --lto full`) vs `17,049,384 B` (`16.26 MiB`, Rust `bench-max`, fat LTO, `codegen-units=1`).
- **`398×`–`1,362×` faster than published `Ghidra 12.2`** headless baselines *(cross-host reference from `fast-decomp/docs/BENCHMARK.md`, 6-core Linux VM — not same-machine)*.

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

| Package | Dependencies | Responsibility | Verified Performance / Test Result |
| --- | --- | --- | --- |
| `core` | *(none)* | IDs, `Va`, `ListRef`, `RegSet` (256-bit), `BitSet`, `Worklist`, `U64Map` (`FxHash`), zero-alloc `Bytes` formatters, `Diagnostic`, frozen `Insn` & `FuncGraph` | Unit tested; `BitSet.reset` truncates & zeroes `0..keep` only |
| `image` | *(none)* | Zero-copy `mmap_ro_os` loader for ELF64 & PE32+ (sections, segments, symbols, imports/exports, PLT/IAT stubs, relocations, `.eh_frame`, `.pdata`, MSVC EH funclets) | **16/16 byte-exact** vs `fd-image --dump` (0 diffs / 288k+ lines); `0.261 ms` on SQLite ELF |
| `x86` | `core` | Flat L1D table-driven x86-64 decoder (Legacy + VEX2/VEX3 + x87, **2,204** encodings, **2,159** deduped templates) + `iced_x86::IntelFormatter`-compatible text formatter | **0/0/0/0/0 errors** across **8,059,911** real insns vs `iced-x86 1.22.0`; **17.3 ns/insn** bench / **27 ns/insn** real `.text` |
| `ir` | `core` | SoA SSA `Function` (`inst_*`, `blk_*`, `edge_*`, `pool`, `site_*`), `AbiDesc` (SysV/Win64), compact `Summary`, reusable `Cfg` & `DomTree` (Cooper–Harvey–Kennedy + preorder `dom_in`/`dom_out`) | Reusable scratch across workers via `clear()` |
| `discover` | `core, image, x86` | Parallel `PoolTasks` function discovery (`ImgSnap` zero-copy view), settle loop (fragments, shared code, noreturn fixpoint), jump tables, pointer candidates, gap scan | **100% exact** on 6 fixtures; **0** size/insn/name/flag diffs on matched funcs across 13 ELF fixtures; `big-elf` `10,980 ms → 426 ms` |
| `lift` | `core, ir, x86` | Direct x86 → SoA SSA lifting (zero `OP_GET_REG`/`OP_SET_REG` form), backward flag liveness & condition fusion, epoch-cleared GVN + inline folding, Braun-style `pending_params` / `finalize_params`, jump-table `OP_SWITCH` | **56.1 ns/insn** microbench; **243–255 ns/insn** 1T on real SQLite/`big-elf` |
| `opt` | `core, ir` | `@overflow(wrap)` bitwidth-exact `eval_*`, single-pass cascading DCE, `dirty_slots` stack slot promotion, SP balance & incoming `stack_bytes`, sound bottom-up callee `Summary` | Eliminated `O(B × S)` `_platform_memset` & redundant full-round re-runs |
| `structure` | `core, ir` | Faithful port of `fd-structure` (`MAX_COND_DEPTH=24`, `TAIL_BLOCKS=6`, `TAIL_EFFECTS=1`, `TAIL_INSTS=40`, `GUARDED_BODY=4`, `DEFAULT_MAX_DEPTH=96`, `CASE_CLIMB_LIMIT=256`), Lengauer–Tarjan `DomTree`, `LoopForest`, `verify_regions_with` + flat fallback | **62/62 tests pass**, **0 heap allocs & 0 buffer copies** steady-state; **91–103 ns/block** |
| `emit` | `core, ir, structure` | Direct streaming C emitter into reusable `std.bytes.Bytes` (zero AST), inline depth 12 + barrier epochs, P1 hidden clobber filtering, parallel-copy sequentializer with cycle-breaking temps, `fd_prelude.h` | **14/14 tests pass**, **0 steady-state allocs**, **IPC 6.00** |
| `cli` | *(all)* | Iterative Tarjan SCC + bottom-up wave scheduler, coarse `n_buckets` `PoolTasks` parallelism, deterministic `1T == 10T` wave snapshots, `functions` / `disasm` / `decompile` / `export` / `info` / `bench` | Byte-identical `1T == 10T` verified on `m`, `sqlite`, `sqlite-pe`, and `big-elf` (`189,634,577 B`) |

### Frozen Core Contracts

1. **`core.Insn`** — Flat `Copy` decoded instruction produced **once** by `x86` and shared by `discover` and `lift`:
   - `va: u64`, `target: u64` (branch/call target or RIP-relative effective VA)
   - `reg_reads: u64`, `reg_writes: u64` (root register bitmask: `0..15` GPR, `16..22` flags, `23..38` XMM, `39..54` YMMH, `55` MXCSR, `56` FS_BASE, `57` GS_BASE, `58..61` x87 `FPR/FPCW/FPSW/FPTW`, `62` AVX-512)
   - `op: u16`, `flags: u16` (`IF_LOCK`, `IF_REP`, `IF_RIP_REL`, `IF_VEX`, `IF_FAR`, `IF_STACK_OP`, …), `flow: u8`, `len: u8`, `cc: u8`, `op_count: u8`, `flag_reads/writes/undef: u8`, `vec_bits: u8`
   - `ops: [core.Operand; 4]` (16 bytes each: `kind`, `size`, `reg`, `base`, `index`, `scale`, `seg`, `disp`)
2. **`core.FuncGraph`** — Sorted `FgBlockData[]`, `FgEdge[]`, `CallSite[]`, `JumpTable[]`, `table_targets: Vec<u64>`, optional retained `insns: Vec<Insn>`.
3. **`ir.Function`** — SoA SSA IR (`inst_op/sub/ty/a/b/c/va/prev/next/block/uses`, `blk_first/last/params/live/va`, `edge_target/arg_start/arg_len/case`, shared `pool`, `site_*` with `core.RegSet` R/W/clobber sets). Uses block parameters instead of phi nodes.
4. **`ir.Summary`** — Compact `Copy` interprocedural summary published bottom-up at wave end: `reads/writes/clobbers`, `noreturn`, `balanced`, `variadic`, `stack_bytes`, `param_mask/likely`, `ret_reg/bits/likely/void/float`.
5. **`structure.Regions`** — Exact `Node` (`Block`, `If`, `Switch`, `Loop`), `Cond` (`Leaf`, `Not`, `And`, `Or`), `Case`, `LoopInfo` (`Endless`, `While`, `DoWhile`), `Transfer` (`Next`, `Break`, `Continue`, `Goto`, `Operand`), and `labels` bitset, checked per function by `verify_regions_with` with automatic flat fallback on error.

### Engineering Invariants

- **No invented semantics:** Unlifted or complex instructions emit explicit `OP_UNKNOWN` bounded by the decoder's exact read/write/flag/memory sets; unresolved indirect jumps stay explicit `OP_INDIRECT_JUMP`.
- **Determinism:** Wave summaries are committed at wave barriers rather than mid-wave, ensuring byte-identical output for `--jobs 1` and `--jobs 10`.
- **Blood-specific hot-path optimizations discovered via `sample` + `llvm-objdump`:**
  - Replaced `for i in 0..n { v[i] = val }` reset loops with `v.slice_mut(0, keep)` (hoists Blood's static-buffer `cbz cap, grow_helper` guard out of inner loops).
  - Applied `@overflow(wrap)` on hash, decoder, bitwidth-exact `eval`, and index arithmetic loops to eliminate release-mode overflow trap checks.
  - Truncated reusable `BitSet` / `Vec` buffers and zeroed only `0..min(needed, len)` (plus `dirty_slots` tracking in `opt/stack.blood`) — killed a `_platform_memset` hotspot that originally consumed **21.7% of all CPU**.
  - Replaced `O(blocks²)` linear `local` scanning in `discover/driver.blood` `gap_stage` with `exp.overlay` + monotonic range cursors (`10,980 ms → 426 ms` on `big-elf-musl`).
  - Replaced per-large-function singleton `PoolTasks` chunks with coarse `n_buckets` round-robin buckets (stopped `Worker.new()` from firing ~3,500× per run) and pre-sized the output buffer to `64 B/insn`.

---

## Benchmarks

### Test Environment & Provenance

| Tool | Version / Commit | Build | Host |
| --- | --- | --- | --- |
| **`flex`** | `17c9571` (2026-12-23) | `blood build cli.main --release --opt 3 --lto full` (`1.61 MiB`) | Apple M1 Max (10c, 32 GiB, macOS arm64) |
| **`fast-decomp`** | `b64727a` (upstream Rust) | `cargo build --profile bench-max` (fat LTO, `codegen-units=1`, `16.26 MiB`) | Apple M1 Max (10c, 32 GiB, macOS arm64) |
| **`IDA Pro 9.4`** | Hex-Rays headless (`idat -B -S`) | Official macOS arm64 release | Apple M1 Max (10c, 32 GiB, macOS arm64) |
| **`Ghidra 12.2`**\* | `ghidra_12.2_PUBLIC_20261016` | Default headless (`JDK 25`, 8 GB cgroup cap) | **6-core x86-64 Linux VM, 11 GB** *(published in `fast-decomp/docs/BENCHMARK.md`, 2026-11-24)* |

\* *Ghidra 12.2 figures are cross-host external references, not same-machine measurements.*

### 1. Live `IDA Pro 9.4` (Hex-Rays) vs `flex` vs `fast-decomp` vs `Ghidra 12.2`*

| Fixture | Funcs (fd) | `flex` 10T export | `fast-decomp` 10T | `IDA Pro 9.4` (wall / RSS / breakdown) | `flex` vs IDA | `Ghidra 12.2`* | `flex` vs Ghidra* |
| --- | ---: | ---: | ---: | --- | ---: | --- | ---: |
| `m-musl-O2` | 103 | **32.7 ms** (10 MB) | 21.2 ms (22 MB) | `2.678 s` · `118.5 MB` (analysis `82.5 ms`, decomp `1.33 s`, 101 fn) | **81.9×** (`11.9×` less RAM) | — | — |
| `lua-musl-O2` | 1,028 | **90.9 ms** (27 MB) | 109.9 ms (69 MB) | `20.426 s` · `197.3 MB` (analysis `2.19 s`, decomp `16.47 s`, 981 fn) | **224.7×** (`7.3×` less RAM) | `36.2 s` · `1.7 GB` | **398×** |
| `sqlite-musl-O2` | 1,999 | **207.7 ms** (91 MB) | 222.7 ms (163 MB) | `131.879 s` · `539.6 MB` (analysis `4.00 s`, decomp `126.00 s`, 1,831 fn) | **634.9×** (`5.9×` less RAM) | `94.3 s` · `1.9 GB` | **454×** |
| `sqlite-pe-O2.exe` | 1,751 | **185.7 ms** (85 MB) | 174.9 ms (141 MB) | `129.940 s` · `579.5 MB` (analysis `4.10 s`, decomp `123.46 s`, 1,783 fn) | **699.7×** (`6.8×` less RAM) | `253.0 s` · `5.0 GB` | **1,362×** |

### 2. Full 16-Fixture Export (`export --single-file`, warm median of 5, uncontended)

- **1-thread total (`--jobs 1`):** `fast-decomp` **`35,845.2 ms`** vs `flex` **`13,893.7 ms`** → **`2.58×` faster**
- **10-thread total (`--jobs 10`):** `fast-decomp` **`6,145.8 ms`** (`5.83×` scaling) vs `flex` **`8,650.8 ms`** (`1.61×` scaling) → **`0.71×`** *(dominated by `PoolTasks`/`Fs.write` spike on `big-elf-musl`)*
- **Summed peak RSS (14 standard fixtures):** `fast-decomp` **`1,224 MB`** vs `flex` **`623 MB`** (**`1.96×` lower**)

| Fixture | Format | Funcs | fd 10T ms | flex 10T ms | 10T | fd 1T ms | flex 1T ms | 1T | fd RSS | flex RSS |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m-musl-O0` | ELF64 | 100 | 20.4 | 31.9 | 0.64× | 28.9 | 32.9 | 0.88× | 22 MB | **10 MB** |
| `m-musl-O2` | ELF64 | 103 | 21.2 | 32.7 | 0.65× | 29.0 | 34.0 | 0.85× | 22 MB | **10 MB** |
| `m-musl-O2-stripped` | ELF64 | 99 | 19.9 | 32.7 | 0.61× | 29.6 | 33.0 | 0.90× | 22 MB | **10 MB** |
| `m-pe-O2.exe` | PE32+ | 111 | 19.8 | 27.7 | 0.72× | 20.8 | 28.1 | 0.74× | 19 MB | **7 MB** |
| `minigzip-musl-O2` | ELF64 | 285 | 30.9 | 54.1 | 0.57× | 93.7 | **61.7** | **1.52×** | 38 MB | **15 MB** |
| `lua-musl-O2` | ELF64 | 1,028 | 109.9 | **90.9** | **1.21×** | 335.5 | **126.0** | **2.66×** | 69 MB | **27 MB** |
| `lua-pe-O2.exe` | PE32+ | 919 | 100.3 | **90.2** | **1.11×** | 286.8 | **115.3** | **2.49×** | 69 MB | **26 MB** |
| `cpp-musl-O2` | ELF64 | 1,068 | 62.4 | 79.4 | 0.79× | 193.9 | **92.5** | **2.10×** | 50 MB | **22 MB** |
| `sqlite-musl-Os` | ELF64 | 2,262 | 159.2 | **146.6** | **1.09×** | 779.3 | **290.0** | **2.69×** | 133 MB | **63 MB** |
| `sqlite-musl-O2` | ELF64 | 1,999 | 222.7 | **207.7** | **1.07×** | 1,085.7 | **399.8** | **2.72×** | 163 MB | **91 MB** |
| `sqlite-musl-O2-stripped` | ELF64 | 1,986 | 223.0 | **212.8** | **1.05×** | 1,078.3 | **406.6** | **2.65×** | 162 MB | **87 MB** |
| `sqlite-musl-O3` | ELF64 | 1,898 | 262.0 | **244.6** | **1.07×** | 1,461.3 | **499.2** | **2.93×** | 182 MB | **103 MB** |
| `sqlite-musl-O0` | ELF64 | 3,040 | 166.1 | **152.7** | **1.09×** | 873.2 | **323.3** | **2.70×** | 132 MB | **67 MB** |
| `sqlite-pe-O2.exe` | PE32+ | 1,751 | 174.9 | 185.7 | 0.94× | 870.1 | **361.6** | **2.41×** | 141 MB | **85 MB** |
| `big-elf-musl` | ELF64 | 35,941 | 2,432.9 | 4,682.7 | 0.52× | 15,011.2 | **5,776.0** | **2.60×** | 482 MB | 583 MB |
| `big-pe-mingw.exe` | PE32+ | 37,240 | 2,120.2 | 2,378.4 | 0.89× | 13,668.0 | **5,313.7** | **2.57×** | 471 MB | 561 MB |

### 3. In-Process Null-Sink Breakdown (`bench --json`, ms)

| Fixture | fd disc | flex disc 10T | flex disc 1T | fd funcs | flex funcs 10T | flex funcs 1T | fd total | flex total 10T | total speedup | funcs speedup |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m-musl-O2` | 1.7 | **1.5** | 1.6 | 7.7 | **6.3** | 7.2 | 10.2 | **8.0** | **1.29×** | **1.22×** |
| `lua-musl-O2` | 11.6 | 15.7 | 14.1 | 73.8 | **46.3** | 80.8 | 87.6 | **62.3** | **1.41×** | **1.60×** |
| `lua-pe-O2.exe` | 10.0 | 12.3 | 12.2 | 61.7 | **46.2** | 70.8 | 75.5 | **59.0** | **1.28×** | **1.34×** |
| `cpp-musl-O2` | 9.9 | **8.8** | 8.9 | 28.1 | 38.8 | 51.4 | 43.5 | 47.9 | 0.91× | 0.73× |
| `sqlite-musl-O2` | 17.5 | 36.7 | 36.7 | 156.1 | **131.2** | 318.9 | 179.6 | **168.3** | **1.07×** | **1.19×** |
| `sqlite-pe-O2.exe` | 12.4 | 24.3 | 24.3 | 124.0 | **122.5** | 294.2 | 143.3 | 147.4 | 0.97× | **1.01×** |
| `big-elf-musl` | 175.6 | 426.4 | 441.3 | 1,855.4 | **799.5** | 4,386.2 | 2,105.5 | **1,231.5** | **1.71×** | **2.32×** |
| `big-pe-mingw.exe` | 170.9 | 1,112.9 | 949.1 | 1,925.3 | 2,295.4 | 4,128.8 | 2,181.8 | 3,425.7 | 0.64× | 0.84× |

---

## Accuracy Verification

All checks run against `fast-decomp` golden outputs with **zero skipped functions** and **no caching**:

- **`image`:** **16/16 fixtures byte-exact** vs `fd-image --dump` (0 diffs across 288k+ lines).
- **`x86`:** **8,059,911 real instructions** cross-checked vs `iced-x86 1.22.0` (`len_err=0`, `flow_err=0`, `flag_err=0`, `tgt_err=0`, `fmt_err=0`); **686/686** unique fixture opcodes covered.
- **`functions` (Tier a):** **89,746 / 89,830** address matches (**99.91%**), **3/16 byte-exact TSV** (`m-musl-O0/O2/O2-stripped`), **3/16 100% addr & core-4 match** (`m-pe`, `lua-pe`, `sqlite-pe`), and **0 size/insn/name/flag diffs** on matched functions across all 13 ELF fixtures.
- **`disasm` (Tier b):** **6/14 byte-exact** (`m-musl-O0/O2/O2-str`, `m-pe`, `lua-pe`, `sqlite-pe`); remaining 8 ELF fixtures hit **99.4%–99.95% line match**, **0 errors**.
- **`decompile` structural score (Tier c, C-body only — mean of `calls`, `consts`, `refs`, `cfg` Jaccard/similarity per VA):**

| Fixture | Functions | Match ≥0.90 | Avg % | Calls % | Consts % | Refs % | CFG % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m-musl-O0` | 100 / 100 | 35.0% | **81.9%** | 95.7% | 65.5% | 68.6% | **97.7%** |
| `m-musl-O2` | 103 / 103 | 37.9% | **82.6%** | 95.9% | 69.2% | 69.1% | 96.3% |
| `m-musl-O2-stripped` | 99 / 99 | 34.3% | **79.6%** | 98.2% | 62.2% | 61.9% | 96.2% |
| `m-pe-O2.exe` | 111 / 111 | 46.9% | **73.8%** | 69.8% | 76.6% | 69.8% | 87.1% |
| `minigzip-musl-O2` | 285 / 285 | 24.9% | **79.5%** | 90.7% | 57.3% | 75.2% | 94.7% |
| `lua-musl-O2` | 1,030 / 1,028 | 31.5% | **82.3%** | 96.1% | 61.5% | 76.7% | 95.0% |
| `lua-pe-O2.exe` | 919 / 919 | 32.5% | **80.1%** | 81.7% | 65.5% | 80.8% | 93.6% |
| `cpp-musl-O2` | 1,069 / 1,068 | 23.2% | **71.0%** | 55.6% | 62.0% | 73.8% | 92.5% |
| `sqlite-musl-O0` | 3,043 / 3,040 | 27.2% | **84.5%** | 99.4% | 51.7% | 91.7% | 95.2% |
| `sqlite-musl-O2` | 2,004 / 1,999 | 25.7% | **81.1%** | 92.2% | 58.0% | 80.7% | 93.6% |
| `sqlite-musl-O2-stripped` | 1,991 / 1,986 | 22.0% | **77.8%** | **99.7%** | 53.0% | 65.2% | 93.5% |
| `sqlite-musl-O3` | 1,903 / 1,898 | 22.2% | **78.1%** | 83.1% | 57.2% | 78.1% | 93.9% |
| `sqlite-musl-Os` | 2,266 / 2,262 | 30.7% | **84.1%** | 94.6% | 57.6% | 88.8% | 95.3% |
| `sqlite-pe-O2.exe` | 1,751 / 1,751 | 17.8% | **73.7%** | 83.8% | 51.6% | 67.2% | 92.7% |

- **Determinism (`1T == 10T`, byte-exact `cmp`):** PASS on `m-musl-O2` (`215,226 B`), `sqlite-musl-O2` (`14,071,307 B`), `sqlite-pe-O2.exe` (`11,936,583 B`), and `big-elf-musl` (`189,634,577 B`).

---

## CLI Contract

```sh
# Build flex with peak LLVM optimizations (Blood 0.0.19+)
blood build cli.main --release --opt 3 --lto full -o ./flex

# List discovered functions (TSV: address, size, insns, name, flags, c_name, demangled, source, source_file)
./flex functions FILE [--name SUBSTR] [--json]

# Disassemble a single function (exact Intel syntax)
./flex disasm FILE (--function NAME | --address 0xVA) [--jobs N]

# Decompile one function to stdout
./flex decompile FILE (--function NAME | --address 0xVA) [--jobs N] [--addresses] [--no-unthread]

# Export every function in address order (writes fd_prelude.h alongside OUT.c)
./flex export FILE --out OUT.c --single-file [--jobs N]

# Inspect binary metadata or run in-process null-sink benchmark
./flex info FILE
./flex bench FILE [--jobs N] [--repeat N] [--json]
```

Exit codes: `0` ok, `1` problems, `2` bad usage/input.

### Reproducing the `IDA Pro 9.4` Headless Baseline

```sh
# Run Hex-Rays headless over every discovered function with /usr/bin/time -l for peak RSS
/usr/bin/time -l "/Applications/IDA Professional 9.4.app/Contents/MacOS/idat" \
  -B -S"ida_bench.py out.ida.c" BINARY
```

`ida_bench.py` waits for `ida_auto.auto_wait()`, initializes `ida_hexrays.init_hexrays_plugin()`, decompiles every `ea` in `idautils.Functions()`, and records `analysis_s`, `decomp_s`, `total_s`, `funcs`, and `failed`.

---

## Current Limits

- **x86-64 only** (ELF64 and PE32+ Win64); Mach-O, ARM64, and 32-bit x86 are out of scope.
- **10-thread scaling:** `flex` currently scales `1.61×` on 10 cores in `export` vs `fast-decomp`'s `5.83×` due to serial sections in `discover` and `PoolTasks` / `Fs.write` spikes on 36k+ function binaries (`big-elf-musl` `4.68 s` export vs `1.23 s` inproc; `big-pe-mingw.exe` `1.11 s` `discover` vs `171 ms`).
- **Struct-offset folding & demangling:** `consts` averages `52%–77%` primarily because `fast-decomp` folds `*(v1 + 8)` into `->f0x8_64`, and C++ mangled names lower `cpp-musl-O2` call matching to `55.6%`.
- **Output is pseudocode**, not recompilable C source; complex x87/AVX-512/string ops emit bounded `OP_UNKNOWN(...)`.

---

## Fear Mode (Roadmap)

**Fear Mode (`--fear` / `--lang blood`)** is a planned backend layered cleanly on top of `flex`'s existing `lower` + `structure.Regions` pipeline:

1. **`blood check`-clean output:** Emit a valid Blood workspace backed by a thin `fear_prelude.blood` (flat `Mem` struct, `@overflow(wrap)` arithmetic, explicit `fear.unknown(...)` / `fear.trap()`) so the compiler acts as an oracle during refactoring.
2. **SCC-clustered modules:** Split large binaries along Tarjan SCCs + shared `.rodata` strings and globals so each `.blood` file fits cleanly in a human or AI agent context window.
3. **Bottom-up refactoring queue (`fear_index.tsv`):** Export `flex`'s topological wave ordering (leaves → callers, xref counts, string refs, `unknown` counts) so renaming starts at leaf functions and propagates upward.

---

## Upstream & License

`flex` is a rewrite of [DimitriFourny/fast-decomp](https://github.com/DimitriFourny/fast-decomp) (MIT). Third-party benchmark tools (`IDA Pro 9.4`, `Ghidra 12.2`) and corpus targets (`SQLite`, `Lua`, `zlib`/`minigzip`) remain subject to their respective licenses.
