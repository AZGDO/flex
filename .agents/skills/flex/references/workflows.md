# Specialized `flex` Workflows

Load the playbook matching your task. Prefer `flex-mcp` calls when connected;
CLI equivalents are noted where useful.

---

## 1. Whole-binary reconstruction (bottom-up wave loop)

Use this when reconstructing a stripped native binary into clean, verified C or
Blood source code:

1. **Open with a `.flxm` WAL database** so progress survives restarts:
   `flex_open(path="/abs/target", flxm_path="/abs/target.flxm")`
2. **One-shot bootstrap:**
   `flex_auto_map(min_confidence=75, apply_structs=true, run_flirt=true)`
   - Inspect `flex_list_problems()` and `flex_wave_plan(next_limit=20)`.
3. **Work bottom-up by SCC wave (leaves first, wave 0 → wave N):**
   - Call `flex_context_pack(mode="cluster", budget_tokens=6000)` or
     `flex_context_pack(wave=0, budget_tokens=6000)`.
   - Read SCTL-typed C (`p->field_XX`), `typedef struct` decls, decoded `.rodata`
     tables/strings, caller `CallArgHint`s, and callee summaries.
4. **Verify each rewritten function immediately:**
   - `flex_verify_fn(func="0x...", c_source="...", check_tier0_ir=true)`
   - For floating-point return functions (`float`/`double`), set `check_fp_ret=true`.
   - For `void` functions, set `ret_void=true` and optionally `check_call_log=true`.
   - Passing 100% of synthesized vectors auto-marks `STATUS_VERIFIED` in `.flxm`.
5. **Commit wave atomically:**
   - `flex_batch_remap(funcs=[...], syms=[...], types=[...], modules=[...])`
6. **Emit & run end-to-end differential verification:**
   - `flex_emit_project(out_dir="/abs/out", lang="c", style="idiomatic")` (or
     `lang="blood", style="blood-clean"`).
   - `flex_verify_code(lang="c", source_path="/abs/out", run_diff=true, tests=[...])`
     (only when executing the original binary is authorized).

---

## 2. Fear Mode (compiler-checked Blood workspace, `--kernel`, `--native-x64`)

Fear Mode lifts a binary into an SCC-clustered Blood workspace where `blood check`
serves as a live type oracle and unmodeled instructions remain explicit
`fear_unknown*` / `fear_indirect_*` / `fear_trap*` calls:

- **Standard user-mode Fear workspace:**
  - MCP: `flex_fear_workspace(action="export", out_dir="/abs/out_fear")` →
    `flex_fear_workspace(action="check")` → iterate with `list_modules` /
    `read_module` / `write_module` → `build` / `test`.
  - CLI: `flex export /abs/target --out /abs/out_fear --fear --jobs 10 && (cd /abs/out_fear && blood check)`
  - Add `--runnable` for a standalone `main.blood`.
- **Key generated files:** `fear_prelude.blood`, `fear_rodata.blood`,
  `mod_NNNN.blood` (Tarjan SCC clusters), `fear_index.tsv` (14-column bottom-up
  queue), `fear_strings.tsv`, `fear_types.blood`, `fear_classes.tsv`.
- **Freestanding kernel / Windows Ring-0 slice:**
  - `--kernel` (zero `std.*`, freestanding prelude, exports table)
  - `--native-x64` (KASLR `fear_img_va(rva)`, stack-local re-entrant frames,
    `fear_native_manifest.tsv` classifying `safe` vs `raw_asm`)
  - Call-graph slicing: `--export-closure`, `--roots A,B,C`, `--roots-file PATH`,
    `--export-prefix PFX`.

---

## 3. 7-architecture smart patching

Always **inspect → preview → apply → re-inspect → export**:

1. Locate target VA (`flex_inspect_function(target=..., include_disasm=true)`).
2. `flex_patch_inspect(va="0x...")` — check instruction width, valid quick
   transforms, and MIPS/SPARC delay-slot warnings.
3. `flex_patch_preview(va="0x...", kind="invert_branch"|"nop"|"force_jump"|"force_fallthrough"|"ret_zero"|"ret_one"|"ret_neg_one"|"ret_imm"|"breakpoint"|"assemble"|"raw_hex", ...)`
   - `kind="assemble"` accepts symbol names (e.g. `"bl target_fn"` or
     `"mov w0, #1; ret"`) and auto-pads remaining bytes with arch-native NOPs.
4. `flex_patch_apply(va="0x...", kind=..., ...)` — applies to live overlay,
   updates CFG, invalidates decompiler cache, logs undo & `.flxm` WAL.
5. Re-verify logic with `flex_inspect_function(target=..., include_disasm=true)`.
   Revert anytime with `flex_patch_list_revert(action="revert"|"revert_all")`.
6. Export runnable file to a **new** path:
   `flex_patch_export(out_path="/abs/target.patched", chmod_exec=true, codesign_adhoc=true)`.
   (`codesign_adhoc=true` automatically ad-hoc signs Mach-O 64 binaries on macOS.)

---

## 4. Packed, encrypted, or obfuscated binaries (`flex_emu` + `flex_deobf`)

### Static unpacking / buffer decryption via CoW micro-emulator
1. `flex_emu(action="init", entry_va="0x...", call_args=[...])`
   - Optionally stub external imports (`action="stub_import", va=..., name=..., ret_val=...`)
     or add hooks (`action="add_hook"`).
2. `flex_emu(action="run", max_steps=100000, stop_on_self_mod=true)` or
   `flex_emu(action="run_until", stop_va="0x...")`.
   - Use `checkpoint` / `restore` to branch cheaply across paths.
3. Inspect decoded regions with `flex_emu(action="diff_memory")` and
   `flex_emu(action="read_mem", va=..., len=...)`.
4. Commit unpacked bytes directly into the static analysis session:
   `flex_emu(action="commit_to_session")`, then re-inspect or edit function bounds.
5. Shortcut for single decryptor routines:
   `flex_deobf(action="decrypt_buf", entry_va="0x...", va="0x...", len=256, commit=true)`.

### MBA & opaque predicate simplification
- Test a standalone expression (16-vector differential check):
  `flex_deobf(action="expr", expr="(x ^ y) + 2*(x & y)")`
- Simplify an obfuscated function:
  `flex_deobf(action="func", target="0x...")`

---

## 5. VM / bytecode devirtualization (`flex_vm`)

1. `flex_vm(action="trace_vm", entry_va="0x...", call_args=[...], max_steps=50000)`
   (repeat with varied `call_args` to improve path coverage).
2. `flex_vm(action="detect_dispatchers")` — identifies indirect-branch dispatch
   hubs and VIP / VSP / VCTX / VKEY register roles.
3. `flex_vm(action="cluster_handlers")` — groups and MBA-simplifies VM handlers.
4. `flex_vm(action="recover_isa")` and `flex_vm(action="recover_vcfg")`.
5. `flex_vm(action="lift_devirt", func_name="devirt_vm", va="0x...")` — lifts
   recovered vCFG into clean C/Blood and stores metadata in `.flxm`.

Note: record concrete `call_args` and step budgets in your findings; traced vCFG
only proves coverage of observed execution paths.

---

## 6. Live debugging & ASLR snapshot analysis (`flex_dbg`)

Only run within authorized local/remote debugging scope:

1. Check host backend first: `flex_dbg(action="backend_info")` (auto-detects
   macOS `debugserver`, `lldb-server`, or Linux `gdbserver`).
2. Start or attach:
   - `flex_dbg(action="launch", args=[...], disable_aslr=true)`
   - `flex_dbg(action="attach", pid=1234)` or `flex_dbg(action="connect", host="127.0.0.1", port=12345)`
3. Align static session VAs to live memory:
   `flex_dbg(action="modules")` → `flex_dbg(action="rebase_to_live", module_name=...)`.
4. Set breakpoints (`bp_set`, `bp_kind`: 0=sw, 1=hw, 2..4=watchpoints), step or
   run server-side `trace_until(stop_va=..., max_steps=256)`, inspect `registers`,
   `backtrace`, `read_mem`.
5. Capture unpacked/runtime memory straight into a new `flex` analysis session:
   `flex_dbg(action="snapshot_open", regions=[{"va": "0x...", "len": 4096, "name": ".text"}], new_session_id="live_snap")`
   (or export via `snapshot_elf` / `snapshot_flx`).
6. Always `detach` when finished.

---

## 7. Cross-version BinDiff (patch-diffing) & FLIRT library matching

- **Full-body Patch-Diffing (`flex_bindiff` / `flex bindiff`):**
  1. Open both versions with distinct IDs:
     `flex_open(path="/abs/v1", session_id="v1")`
     `flex_open(path="/abs/v2", session_id="v2")`
  2. Triage all changed functions, newly added/removed functions, and added/removed
     strings in one call:
     `flex_bindiff(session_a="v1", session_b="v2", only_changed=true, include_unmatched=true, include_strings_diff=true)`
     (Uses full-body PC-normalized instruction hashing + unique string-ref anchoring,
     so edits past byte 64 and heavily modified stripped functions are matched accurately.)
  3. Inspect exact PC-normalized instruction hunk diffs and semantic constant/struct-offset
     changes (automatically separated from `__LINE__` shift noise):
     `flex_bindiff(session_a="v1", session_b="v2", diff_target="0x...", context_lines=3)`
     or `include_diff=true, diff_limit=8` for the top changed functions.
  4. Port remapped names across versions with `port_names=true, min_similarity=0.85`,
     or inspect changed functions deeply with `flex_context_pack` / `flex_disasm`.
- **FLIRT signatures:**
  - Load existing `.fsig` (`flex_flirt(action="load_fsig", path=...)`) and scan
    (`flex_flirt(action="scan", min_conf=0.5)`), or extract reusable signatures
    from known functions (`add_sig` → `save_fsig`).

---

## 8. Raw firmware, SPTM, kernel emulation & Mach-O `MH_FILESET` kernelcaches

- **Raw firmware / shellcode:**
  - `flex_open_raw(arch="arm32"|"arm64"|"riscv64"|"mips32"|"mips64"|"sparc32"|"sparc64"|"x86_32"|"x86_64", base_va="0x...", entry_va="0x...", is_be=false, path="/abs/blob.bin")`
  - Add known entry points discovered from vector tables or REA firmware maps
    with `flex_edit_function_bounds(action="batch_create", functions=[...])`.
- **Mach-O `MH_FILESET` kernelcaches, ARM64e PAC & chained fixups:**
  - `flex_info(all_fileset=true)` lists embedded kext bundle IDs; `flex_info(convert_va="0x...", strip_pac=true)`,
    `flex_inspect_function`, `flex_disasm`, and `flex_search` automatically report `fileset_entry`
    (the owning kext bundle ID).
  - `flex_disasm(target="0x...", end_va="0x...", annotate=true)` slices any VA range with inline
    ARM64 `ADRP+ADD/LDR/STR` resolved C-strings/symbols and cross-kext ARM64e GOT stub targets.
  - `flex_search(kind="struct_offset", offset="0xbf8", access="all"|"read"|"write")` finds all
    struct-field loads/stores without hand-encoding instructions (skips stack spills by default).
  - `flex_search(kind="data_ptrs", target="0x...", target_end="0x...")` and `kind="xref_target"`
    find raw pointers, Mach-O ARM64e chained-fixup/PAC vtable & dispatch slots, and full ARM64
    `ADRP+ADD/LDR/STR` code references.
  - `flex_read_memory(va="0x...", len=240, format="struct_table", stride=24, decode_chained=true)`
    (or `format="ptr_table"`) dumps fixed-stride dispatch/descriptor tables with automatic
    chained-fixup/PAC pointer, symbol, and string resolution.
- **ARM64 kernel / SPTM micro-emulation (`flex_emu`):**
  - `flex_emu` executes ARM64 `MRS`/`MSR`/`SYS`/`DC ZVA`/`TLBI`/`CAS`/LSE atomics
    (`LDADD`/`LDCLR`/`LDSET`/`SWP`)/`LDXR`/`STXR`/`LDXP`/`STXP` and strips PAC bits on
    `RETAA`/`RETAB`/`BLRAA`/`BRAA`.
  - Configure Apple/EL1 system registers with `flex_emu(action="set_sysreg", reg="s3_6_c15_c11_1", value="0x...")`,
    map synthetic hardware MMIO ranges with `flex_emu(action="map_mem", va="0x...", len=4096, is_mmio=true, default_val="0x...")`,
    trap panic helpers with `add_hook`, and inspect `call_log`, `sysreg_events`, and `mmio_events` directly from `run`/`trace`.
