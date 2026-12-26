# flex Architecture & Frozen Contracts

`flex` is a high-speed Blood rewrite of `fast-decomp` (x86-64 ELF64 + PE32+ static decompiler) targeting 100x+ speedup on Apple M1 Max (10 cores, 32 GiB RAM) while matching accuracy tiers (a) exact `functions` list, (b) exact `disasm` text, and (c) >=95% structural C match.

## Package Layout & Ownership (no circular deps)

```
core        (@fd-audit)   ids, Va, ListRef, RegSet, BitSet, Worklist, U64Map (FxHash), fmt, Diagnostic, Insn, FuncGraph
ir          (@fd-audit)   Ty/Sub/Op constants, SoA SSA Function, AbiDesc (SysV/Win64), Summary, Cfg, DomTree
image       (@imager)     zero-copy mmap ELF64 + PE32+ loader -> Image
x86         (@decoder)    table-driven x86-64 decoder -> core.Insn + Intel-syntax formatter
discover    (@discover)   parallel function discovery + CFG recovery -> Program { FuncGraph[], call graph }
lift        (@lifter)     direct x86 -> SoA SSA IR (GVN/peephole, flag liveness, sp slot promotion)
opt         (@lifter)     simplifier, stack analysis, interface/Summary, unthread
structure   (@structurer) LoopForest, Regions, structure(), verify_regions(), Metrics
emit        (@emitter)    lower/coalesce, direct C printer into std.bytes.Bytes, headers, fd_prelude.h
cli         (@fd-audit)   pipeline driver, SCC/unit scheduler (PoolTasks), CLI commands & export sinks
```

Dependency DAG:
- `core`: none
- `image`: none (standalone zero-copy loader)
- `ir`: `core`
- `x86`: `core`
- `discover`: `core`, `image`, `x86`
- `lift`: `core`, `ir`, `x86`
- `opt`: `core`, `ir`
- `structure`: `core`, `ir`
- `emit`: `core`, `ir`, `structure`
- `cli`: all

## Frozen Contracts

### 1. `core.Insn` (`core/insn.blood`)
Flat `Copy` decoded instruction produced ONCE by `x86`, shared by `discover` and `lift`:
- `va: u64`, `target: u64` (direct branch/call target or RIP-rel effective VA, else 0)
- `reg_reads: u64`, `reg_writes: u64` (root register bitmask: 0..15 GPR, 16..22 flags, 23..38 XMM, 39..54 YMMH, 55 MXCSR, 56 FS_BASE, 57 GS_BASE, 58..61 x87, 62 AVX512)
- `op: u16` (mnemonic id defined by `x86`)
- `flags: u16` (`IF_LOCK`, `IF_REP`, `IF_REPNE`, `IF_OPSIZE`, `IF_ADDRSIZE`, `IF_REX_W`, `IF_RIP_REL`, `IF_VEX`, `IF_BRANCH_SHORT`, `IF_MEM_READ`, `IF_MEM_WRITE`, `IF_STACK_OP`, `IF_NOP`, `IF_FAR`, `IF_COND_EXEC`)
- `flow: u8` (`FLOW_NEXT..FLOW_UNKNOWN`)
- `len: u8`, `cc: u8` (`CC_O..CC_G` / `CC_NONE`), `op_count: u8` (0..4)
- `flag_reads / flag_writes / flag_undef: u8` (`FL_CF..FL_DF`)
- `vec_bits: u8` (0=scalar, 1=128, 2=256, 3=512)
- `ops: [core.Operand; 4]` (16 bytes each: `kind`, `size`, `reg`, `base`, `index`, `scale`, `seg`, `pad`, `disp`)

### 2. `core.FuncGraph` (`core/func_graph.blood`)
Output of `discover`, input to `lift` and `disasm`:
- `entry: u64`
- `blocks: Vec<FgBlockData>` sorted by `start` (`start`, `end`, `end_kind`, `end_target`, `has_end_target`, `edges`, `calls`, `insns`)
- `edges: Vec<FgEdge>` (`kind`: `EDGE_*`, `case_index`, `target` FgBlock id)
- `calls: Vec<CallSite>` (`va`, `target`, `has_target`, `noreturn`)
- `tables: Vec<JumpTable>` (`table_va`, `entry: EntryEncoding`, `load_va`, `bound_proven`, `targets: ListRef`)
- `table_targets: Vec<u64>`
- `insns: Vec<Insn>` (optional retained decoded insns so `lift` avoids re-decoding)

### 3. `ir.Function` (`ir/function.blood`, `ir/ops.blood`)
SoA SSA IR container, reusable per worker via `clear()`:
- `form`: `FORM_REG = 0` or `FORM_SSA = 1`; `va`, `entry`, `abi_id` (`ABI_SYSV=0`, `ABI_WIN64=1`)
- Instructions (SoA): `inst_op: Vec<u8>`, `inst_sub: Vec<u8>` (`pack_sub(kind, lane)`), `inst_ty: Vec<u16>` (bit width 0..512), `inst_a/b/c: Vec<u32>`, `inst_va: Vec<u64>`, `inst_prev/next/block: Vec<u32>`, `inst_uses: Vec<u32>`
- Blocks (SoA): `blk_first/last/params: Vec<u32>`, `blk_live: Vec<bool>`, `blk_va: Vec<u64>`
- Edges (SoA): `edge_target/arg_start/arg_len: Vec<u32>`, `edge_case: Vec<u64>`
- Shared operand pool `pool: Vec<u32>` (variadic operands + edge arguments)
- Sites (SoA): `site_target`, `site_has_target`, `site_writes/clobbers: Vec<core.RegSet>`, `site_mem`, `site_reason`, `site_noreturn`, `site_reads: Vec<core.ListRef>`, `site_reg_pool: Vec<u16>`
- Root registers: `core.RREG_RAX (0)..RREG_R15 (15)`, `CF..DF (16..22)`, `XMM0..15 (23..38)`, `YMM0H..15H (39..54)`, `MXCSR (55)`, `FS_BASE (56)`, `GS_BASE (57)`, `FPR0..7 (58..65)`, `FPCW/FPSW/FPTW (66..68)`, `AVX512 (69)`.
- Reusable `ir.Cfg` and `ir.DomTree` (Cooper-Harvey-Kennedy + preorder `dom_in`/`dom_out`).

### 4. `ir.Summary` (`ir/abi.blood`)
Compact `Copy` interprocedural summary published bottom-up per function:
- `known: bool`, `reads/writes/clobbers: core.RegSet`, `noreturn`, `balanced`, `variadic`, `stack_bytes: u32`, `read_widths: u32`, `param_mask/param_likely: u16`, `ret_reg/ret_bits: u16`, `ret_likely/ret_void/ret_float: bool`.

### 5. `image.Image` (owned by `@imager` in `flex/image/`)
Zero-copy mmap ELF64/PE32+ loader mirroring `fd-image`.

### 6. `structure.Regions` (owned by `@structurer` in `flex/structure/`)
Mirrors `fd-structure/src/regions.rs` 1:1 (Block/If/Switch/Loop nodes, Cond trees, Transfers, labels, is_copy, verify_regions, Metrics).

## CLI Contract (mirrors fast-decomp)
- `flex functions FILE [--name SUBSTR] [--json]` (exact TSV header + columns vs fast-decomp)
- `flex disasm FILE (--function NAME | --address 0xVA) [--jobs N]` (exact text vs fast-decomp)
- `flex decompile FILE (--function NAME | --address 0xVA) [--jobs N] [--addresses] [--no-unthread]`
- `flex export FILE --out OUT.c --single-file [--jobs N]` (address order, each fn starts `/* NAME @ 0xADDR`, writes `fd_prelude.h` next to it)
- `flex info FILE`
- `flex bench FILE [--jobs N] [--repeat N] [--json]`
- Exit codes: 0 ok, 1 problems, 2 bad usage/input.

## Accuracy & Speed Rules
- No invented semantics: unknown insns stay explicit `OP_UNKNOWN` bounded by decoder R/W sets; unresolved indirect jumps stay `OP_INDIRECT_JUMP`.
- Deterministic output for any `--jobs`.
- Zero per-instruction heap allocation on hot paths; reuse buffers via `clear()`.
- Use `@overflow(wrap)` on hash/wrap arithmetic hot paths.
- Target: ~60-80 ns CPU/insn end-to-end (100x+ vs fast-decomp release).
