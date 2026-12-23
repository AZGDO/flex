<p align="center">
  <img src="docs/assets/flex-blades.png" alt="FLEX spelled out in brushed-steel snap-off stationery-knife blades" width="840">
</p>

<h1 align="center">flex</h1>

<p align="center">
  <strong>Multi-architecture static decompiler written in Blood.</strong><br>
  Single native binary · Direct-SSA lifting · Zero-AST streaming · Compiler-checked Fear Mode workspaces
</p>

<p align="center">
  <a href="https://azgdo.github.io/flex/"><strong>Website &amp; Interactive Explorer »</strong></a> ·
  <a href="#fear-mode">Fear Mode</a> ·
  <a href="#architecture">Architecture</a> ·
  <a href="#formats--architectures">Formats &amp; Architectures</a> ·
  <a href="#metadata-recovery">Metadata Recovery</a> ·
  <a href="#cli-reference">CLI Reference</a>
</p>

---

## Overview

`flex` is a self-contained static disassembler, analyzer, and decompiler written in **Blood (`0.0.19`)**. Rather than wrapping external disassembler or object-parsing libraries, `flex` ships a **15-package acyclic Blood workspace** compiling to a single native executable (`blood build cli.main --release --opt 3 --lto full -o ./flex`, ~2.0 MiB with all 6 architectures and Fear Mode enabled).

It is designed around four engineering goals:

1. **Speed without cutting corners:** zero-copy `mmap` image loading, flat L1D table-driven x86-64 decoding, direct-SSA SoA IR, reusable scratch arenas, and coarse wave-parallel execution.
2. **Honest semantics:** unmodeled instructions remain explicit (`OP_UNKNOWN` / `fear_unknown_mem`), unresolved indirect jumps stay explicit (`OP_INDIRECT_JUMP` / `fear_indirect_jump`), and traps never fabricate fake logic.
3. **Deterministic output:** byte-identical results across thread counts (`--jobs 1 == --jobs 10` verified via `cmp`).
4. **Refactoring-ready output (`--fear`):** emits SCC-clustered, `blood check`-clean Blood workspaces so humans and automated tooling can refactor real binaries with the compiler acting as a type oracle.

---

## Formats & Architectures

| Format / Architecture | `info` | `functions` | `disasm` | `decompile` | `export --fear` |
| --- | :---: | :---: | :---: | :---: | :---: |
| **ELF64 / PE32+ x86-64** | full | full | full (Intel) | full SSA → C & Fear | SCC workspace + `fear_index.tsv` + `fear_types.blood` |
| **Mach-O 64 (thin & fat) AArch64 + ObjC** | full | full | full | structured C & Fear | `blood check` & `blood build` clean |
| **ELF64 AArch64** | multi-arch | full | full | Fear Mode | `blood check` clean |
| **ELF32 / PE32 x86-32 (IA-32)** | multi-arch | full | full (Intel) | Fear Mode | `blood check` clean |
| **ELF32 ARM32 (ARMv7-A)** | multi-arch | full | full | Fear Mode | `blood check` clean |
| **ELF64 RISC-V (`RV64IM` + basic RVC)** | multi-arch | full | full | Fear Mode | `blood check` clean |
| **ELF32 / ELF64 MIPS (LE & BE)** | multi-arch | full | full | Fear Mode | `blood check` clean |

### x86-64 Pipeline Details
- **`image`:** zero-copy `mmap_ro_os` loader covering sections, symbols, imports/exports, PLT/IAT stubs, relocations, `.eh_frame`, `.pdata`, TLS callbacks, COFF symbols, and MSVC EH funclets.
- **`x86`:** flat L1D table-driven decoder covering Legacy + VEX2/VEX3 + x87 (**2,204** encodings, **2,159** deduplicated templates) plus Intel-syntax formatting.
- **`discover`:** parallel `PoolTasks` function discovery (`ImgSnap`), settle loop (fragments, shared code, noreturn fixpoint), jump-table recovery, pointer candidates, and monotonic gap scanning.
- **`lift` → `opt` → `structure` → `emit`:** direct x86 → SoA SSA IR (no `GET_REG`/`SET_REG` pass), backward flag liveness & fusion, epoch-cleared GVN, Braun-style `pending_params`/`finalize_params`, `dirty_slots` stack slot promotion, Lengauer–Tarjan dominators, verified `Regions` tree with flat fallback, and zero-AST streaming C/Blood printing into reusable `std.bytes.Bytes`.

---

## Fear Mode

**Fear Mode (`--fear` / `--lang blood`)** emits a valid, self-contained **Blood workspace** instead of C text so the Blood compiler acts as a live refactoring oracle:

- **`fear_prelude.blood` (`namespace fear_out`):** flat byte-addressed `Mem` struct (bounds-checked LE loads/stores for `u8/16/32/64`, `i8/16/32/64`, `f32/f64`), `@overflow(wrap)` integer/bit/float helpers, and explicit `fear_unknown` / `fear_unknown_mem` / `fear_undef` / `fear_trap*` / `fear_indirect_call` / `fear_indirect_jump` / `fear_syscall` / `fear_import_stub` markers.
- **SCC-clustered modules (`mod_NNNN.blood`):** groups functions along Tarjan strongly connected components (mutually recursive SCCs stay together) with context-sized budgets (`25` funcs / `1,400` insns / `48 KB` default), deterministic collision-free `f_*` identifiers (truncated safely to `< 128` bytes), `while true` loops, flat `match __pc` switch dispatch, and `Vec<u64>` register banks for large functions.
- **Bottom-up refactoring queue (`fear_index.tsv` & `fear_strings.tsv`):** exports topological wave order (leaves → callers, tie-broken by VA) with `wave`, `scc_id`, `module`, `va`, `name`, `blood_name`, `size`, `insns`, `callers`, `callees`, `unknowns`, `indirects`, `string_refs`, and `flags`.
- **Recovered metadata (`fear_types.blood`):** exports demangled C++/Rust/MSVC symbol mappings, Objective-C classes/ivars/properties/protocols, DWARF structs/unions with member byte offsets, subprogram ranges, and CodeView PDB references.
- **Struct-field offset annotations (`emit/fear_fold.blood`):** automatically annotates `fear_load_*` / `fear_store_*` lines matching recovered DWARF/ObjC offsets with end-of-line `// field: Owner.name (+0xOFF)` comments without breaking Blood syntax.

### Example: Decompiled ARM64 Objective-C Method (`-[Greeter greet:]`)

Structured C (`./flex decompile test_objc_arm64 --function '-[Greeter greet:]'`):
```c
// -[Greeter greet:] @ 0x100000868 | arch=arm64 | insns=10 | blocks=1
uint64_t f___Greeter_greet__(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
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
}
```

Fear Mode Blood (`./flex decompile test_objc_arm64 --function '-[Greeter greet:]' --fear`):
```blood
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

Verified `blood check`-clean targets (`0` errors, `0` warnings):
- **x86-64 ELF64:** `m-musl-O2` *(also `blood build` clean)*, `lua-musl-O2`, `sqlite-musl-O2`, `cpp-musl-O2`
- **x86-64 PE32+:** `m-pe-O2.exe`
- **ARM64 Mach-O:** `test_objc_arm64` *(also `blood build` clean)*, `test_cpp_arm64`

---

## Metadata Recovery

All metadata parsers live in pure Blood inside [`image/`](image/) with zero external dependencies:

- **Mach-O 64 (`image/macho.blood`):** thin `MH_MAGIC_64` and universal/fat (`FAT_MAGIC` / `FAT_MAGIC_64`), `LC_SEGMENT_64`, `LC_SYMTAB`, `LC_MAIN`/`LC_UNIXTHREAD`, `LC_UUID`, `LC_LOAD_DYLIB` variants, `LC_FUNCTION_STARTS`, `LC_DATA_IN_CODE`, modern `LC_DYLD_CHAINED_FIXUPS`, and legacy `LC_DYLD_INFO`/`LC_DYLD_INFO_ONLY` rebase & bind opcode walkers.
- **Objective-C 64-bit (`image/objc.blood`):** `__objc_classlist`, metaclasses, `__objc_catlist`, `__objc_protolist`, ivars, properties, and both classic 24-byte `method_t` lists and modern arm64 relative small method lists (`0x80000000`). Automatically emits `-[Class sel:]` / `+[Class sel:]` symbols.
- **DWARF v2–v5 (`image/dwarf.blood`):** parses ELF `.debug_*` and Mach-O `__debug_*`, including DWARF v5 `DW_FORM_strx*` (`__debug_str_offs`) and `DW_FORM_addrx*` (`__debug_addr`). Recovers subprograms (`name`, `linkage_name`, `low_pc`/`high_pc`), structs/classes/unions with member offsets, and base/typedef/enum types.
- **Microsoft PDB MSF 7.00 (`image/pdb.blood`):** multi-block MSF container reassembly, Stream 1 (PDB Info version/signature/age/GUID + `matches_codeview`), Stream 2 (TPI `LF_CLASS`/`LF_STRUCTURE`/`LF_UNION`/`LF_ENUM` + `LF_FIELDLIST`/`LF_MEMBER` fields), Stream 3 (DBI), and symbol records (`S_PUB32`, `S_GPROC32`/`S_LPROC32`, `S_GDATA32`/`S_LDATA32`, `S_UDT`).
- **Symbol Demangler (`image/demangle.blood`):** Itanium C++ (`_Z` and Mach-O `__Z`, templates, ctors/dtors, operators, clone suffixes like `.isra.0`), Rust legacy (`_ZN...E`, hash strip, `$LT$`/`$GT$` unescaping) & v0 (`_R...`), and MSVC (`?...`).
- **Multi-Arch Loader (`image/elf_multi.blood`):** ELF32/ELF64 (LE & BE) and PE32 (`0x014c`) loader dispatching x86-32, ARM32, AArch64, RISC-V 64, and MIPS32/64.

---

## Architecture

### 15-Package Acyclic Workspace DAG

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
```

| Package | Dependencies | Responsibility |
| --- | --- | --- |
| `core` | *(none)* | IDs, `Va`, `ListRef`, `RegSet` (256-bit), `BitSet`, `Worklist`, `U64Map` (`FxHash`), zero-alloc `Bytes` formatters, frozen `Insn` & `FuncGraph` |
| `image` | *(none)* | Zero-copy ELF64/32, PE32+/32, Mach-O 64 (thin/fat), ObjC, DWARF v2–v5, PDB MSF 7.00, C++/Rust/MSVC demangler |
| `ir` | `core` | SoA SSA `Function` (`inst_*`, `blk_*`, `edge_*`, `pool`, `site_*`), `AbiDesc`, compact `Summary`, reusable `Cfg` & `DomTree` |
| `x86` | `core` | Flat L1D table-driven x86-64 decoder (`2,204` encodings) + Intel formatter |
| `x86_32` | `core` | IA-32 protected-mode decoder, Intel formatter, Fear Mode Blood emitter |
| `arm64` | `core` | AArch64 decoder, formatter, Fear Mode Blood emitter, structured C emitter (stack-slot & `ADRP` folding) |
| `arm32` | `core` | ARMv7-A / AArch32 decoder, formatter, Fear Mode Blood emitter |
| `riscv64` | `core` | RV64IM + basic RVC 16-bit decoder, formatter, Fear Mode Blood emitter |
| `mips` | `core` | MIPS32/MIPS64 LE & BE decoder, formatter, Fear Mode Blood emitter |
| `discover` | `core, image, x86` | Parallel function discovery (`ImgSnap`), settle loop, jump tables, noreturn fixpoint, gap scan |
| `lift` | `core, ir, x86` | Direct x86 → SoA SSA lifting, flag liveness & fusion, epoch GVN, Braun block params |
| `opt` | `core, ir` | `@overflow(wrap)` bitwidth-exact `eval_*`, cascading DCE, `dirty_slots` stack promotion, bottom-up `Summary` |
| `structure` | `core, ir` | LoopForest, `Regions` (`If`/`Switch`/`Loop`), Lengauer–Tarjan dominators, `verify_regions_with` + flat fallback |
| `emit` | `core, ir, structure` | Zero-AST streaming C & Fear Mode Blood emitters, `fear_prelude.blood`, `fear_fold.blood` field-offset annotator |
| `cli` | *(all)* | Tarjan SCC wave scheduler, coarse `n_buckets` `PoolTasks`, Fear Mode cluster/index generators, multi-arch driver, CLI |

---

## CLI Reference

### Build
```sh
# Requires Blood 0.0.19+
blood build cli.main --release --opt 3 --lto full -o ./flex
```

### Commands
```sh
# Inspect container headers, sections, symbols, demangled counts, ObjC, DWARF, and PDB refs
./flex info BINARY

# List discovered functions (exact TSV)
./flex functions BINARY [--name SUBSTR] [--json]

# Disassemble a function by raw/demangled name or address
./flex disasm BINARY (--function NAME | --address 0xVA) [--jobs N]

# Decompile one function to C (default) or Fear Mode Blood (--fear / --lang blood)
./flex decompile BINARY (--function NAME | --address 0xVA) [--fear | --lang c|blood] [--addresses] [--jobs N]

# Export full binary to C (--single-file) or SCC-clustered Fear Mode Blood workspace
./flex export BINARY --out OUT [--fear | --lang c|blood] [--single-file] [--jobs N]

# In-process benchmark with per-phase timing JSON
./flex bench BINARY [--jobs N] [--repeat N] [--json]
```

Exit codes: `0` ok, `1` runtime/IO error, `2` invalid usage/input (e.g., unknown `--lang`).

---

## Verification & Performance Snapshot

Core engineering checks performed on Apple M1 Max (10 cores, 32 GiB, macOS arm64):

- **Decoder accuracy:** `0` length/flow/flag/target/format errors across **8,059,911** real x86-64 instructions cross-checked against `iced-x86 1.22.0` (`17.3 ns/insn` bench, `27 ns/insn` real `.text`).
- **Image loader:** **16/16** ELF64/PE32+ fixtures byte-exact (`0` diffs across 288k+ lines); `sqlite-musl-O2` loads in `0.261 ms`.
- **Function & disasm parity:** **89,746 / 89,830** address matches (`99.91%`); `6/14` byte-exact disassembly fixtures, remaining ELF fixtures at `99.4%–99.95%` line match.
- **Determinism (`1T == 10T`, byte-exact `cmp`):** verified on C exports up to `big-elf-musl` (`189,634,577 B`) and on Fear Mode workspaces (`m-musl-O2`, `lua-musl-O2`).
- **Throughput & footprint:** `m-musl-O2` exports in `32.7 ms` (`10 MB` RSS), `lua-musl-O2` in `90.9 ms` (`27 MB` RSS), `sqlite-musl-O2` in `207.7 ms` (`91 MB` RSS), and `big-elf-musl` (`35,941` functions, `3.23M` insns) in `1.23 s` in-process (`799.5 ms` decompile phase).
- **Package tests:** unit suites pass across `structure` (`62/62`), `emit` (`14/14` + `7/7` fold), `image` (`131/131` + Mach-O/ObjC/DWARF/demangle/PDB/dyld_info + `8/8` multi-arch), `arm64` (`12/12`), `arm32` (`14/14`), `riscv64` (`12/12`), `mips` (`12/12`), and `x86_32` (`12/12`).

For interactive charts and optional external comparison data (`IDA Pro 9.4`, published `Ghidra 12.2`, and upstream `fast-decomp`), see the **[live site](https://azgdo.github.io/flex/)**.

---

## Upstream & License

Started as a Blood rewrite of [DimitriFourny/fast-decomp](https://github.com/DimitriFourny/fast-decomp) (MIT). Third-party target binaries used in local verification (`SQLite`, `Lua`, `zlib`/`minigzip`) remain subject to their respective licenses.
