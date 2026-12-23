# flex

**Static x86-64 ELF64 & PE32+ decompiler written in [Blood](https://blood.dev).**

Live page: **https://azgdo.github.io/flex/**

![FLEX brushed-steel blade logo](assets/flex-blades.png)

## Verified Benchmarks (Apple M1 Max, 10 cores, 32 GiB)

| Fixture | `flex` (10T export) | `fast-decomp` (`bench-max`) | `IDA Pro 9.4` (Hex-Rays) | `Ghidra 12.2`* |
|---|---:|---:|---:|---:|
| `m-musl-O2` (103 fn) | **32.7 ms** (10 MB) | 21.2 ms (22 MB) | 2.68 s (118.5 MB) — **82×** | — |
| `lua-musl-O2` (1,028 fn) | **90.9 ms** (27 MB) | 109.9 ms (69 MB) | 20.43 s (197.3 MB) — **225×** | 36.2 s (1.7 GB) — **398×** |
| `sqlite-musl-O2` (1,999 fn) | **207.7 ms** (91 MB) | 222.7 ms (163 MB) | 131.88 s (539.6 MB) — **635×** | 94.3 s (1.9 GB) — **454×** |
| `sqlite-pe-O2.exe` (1,751 fn) | **185.7 ms** (85 MB) | 174.9 ms (141 MB) | 129.94 s (579.5 MB) — **700×** | 253.0 s (5.0 GB) — **1,362×** |
| `big-elf-musl` (35,941 fn) | 1,231.5 ms inproc (4,682.7 ms export) | 2,105.5 ms inproc (2,432.9 ms export) | — | — |

- **1-thread total (16 fixtures, `export --single-file`):** `flex` **13.89 s** vs `fast-decomp bench-max` **35.85 s** (**2.58× faster**).
- **Binary size:** **1.61 MiB** Blood vs **16.26 MiB** Rust (`10.09×` smaller).
- **Accuracy:** `image` 16/16 byte-exact vs `fd-image`; `x86` 0 errors across 8,059,911 real instructions vs `iced-x86`; `functions` 89,746 / 89,830 (99.91%); `disasm` 6/14 byte-exact (0 errors).
- *\*Ghidra 12.2 numbers are published external references from `fast-decomp/docs/BENCHMARK.md` (measured 2026-11-24 on a 6-core Linux VM).*

## Upstream

Rewrite of [DimitriFourny/fast-decomp](https://github.com/DimitriFourny/fast-decomp) (MIT).
