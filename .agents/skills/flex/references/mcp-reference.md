# `flex-mcp` Reference (43 Tools, 3 Resources, 2 Prompts)

`flex-mcp` is a standalone pure-Blood stdio MCP server (newline-delimited
JSON-RPC 2.0, MCP `2024-11-05` / `2025-03-26` / `2025-06-18`, 32 MiB max line).

```sh
flex-mcp [--open BINARY] [--db PATH.flxm] [--version] [--help]
```

## Register `flex-mcp`

Register `flex-mcp` as its own MCP server entry named `flex` (keep any existing
`rea` MCP entry untouched).

**Generic MCP JSON (Claude Desktop, Cursor, Claude Code `.mcp.json`):**

```json
{
  "mcpServers": {
    "flex": {
      "command": "/absolute/path/to/flex-mcp",
      "args": []
    }
  }
}
```

**Claude Code CLI:**

```sh
claude mcp add flex -- /absolute/path/to/flex-mcp
```

**Codex (`~/.codex/config.toml`):**

```toml
[mcp_servers.flex]
command = "/absolute/path/to/flex-mcp"
args = []
```

Prebuilt `flex` and `flex-mcp` binaries are published in
[AZGDO/flex Releases](https://github.com/AZGDO/flex/releases), or build from
source with Blood `0.0.19+`:

```sh
blood build cli.main --release --opt 3 -o ./flex
blood build mcp.main --release --opt 3 -o ./flex-mcp
```

## Common parameter conventions

- **Addresses (`target`, `va`, `func`, `entry_va`, `new_base`, ...):** accept
  hex strings (`"0x100001240"`), decimal integers/strings, interior VAs inside a
  function, or raw/demangled/remapped symbol names.
- **Sessions:** `session_id` (alias `session` on Group 8 tools) is optional and
  defaults to the active session.
- **Token/output budgets:** use `budget_tokens` in `flex_context_pack`, and
  `max_chars` / `compact` / `offset` / `limit` in inspection and list tools.
  If a response returns `truncated: true`, page forward with `next_offset`
  rather than repeating the same call.

---

## Tool catalog (43 tools)

### Group 1 — Session & binary management (5 tools)

| Tool | Required args | Key optional args & purpose |
| :--- | :--- | :--- |
| `flex_open` | `path` | `session_id`, `flxm_path`, `flx_path` — open ELF64/32, PE32+/32, Mach-O 64 (thin/fat/`MH_FILESET`), attach `.flxm` WAL DB or `.flx` SQLite DB; returns overview & wave summary. |
| `flex_open_raw` | `arch`, `base_va` | `path` or `hex_bytes`, `entry_va`, `is_be`, `label`, `session_id`, `flxm_path` — load raw firmware/shellcode (`arch`: `x86_64`, `arm64`, `x86_32`, `arm32`, `riscv64`, `mips32`, `mips64`, `sparc32`, `sparc64`). |
| `flex_sessions` | *(none)* | `action` (`list`\|`use`\|`close`), `session_id` — list open sessions, switch active session, or close a session. |
| `flex_info` | *(none)* | `convert_va`, `convert_rva`, `convert_file_off`, `strip_pac`, `all_fileset`, `fileset_limit`, `session_id` — binary metadata, `MH_FILESET` entries + per-VA `fileset_entry` kext attribution, PE `.pdata`/SEH/DVRT counts, coordinate conversion, ARM64e PAC stripping. |
| `flex_rebase` | `new_base` | `session_id` — shift image base VA and all segments, functions, symbols, xrefs, annotations, and patches. |

### Group 2 — Navigation, discovery & search (6 tools)

| Tool | Required args | Key optional args & purpose |
| :--- | :--- | :--- |
| `flex_list_functions` | *(none)* | `filter`, `wave`, `status` (`unmapped`\|`in_progress`\|`analyzed`\|`mapped`\|`verified`), `module`, `sort` (`va`\|`wave`\|`size`\|`callers`\|`name`), `offset`, `limit` (default 200, max 2000). |
| `flex_list_segments` | *(none)* | `session_id` — memory segments/sections with VA range, file offset, `rwx` perms, class (`CODE`/`RODATA`/`DATA`/`BSS`). |
| `flex_list_imports_exports` | *(none)* | `filter`, `kind` (`both`\|`imports`\|`exports`), `limit` (default 500) — imports (with stub VA & GOT slot VA) and exports. |
| `flex_list_strings` | *(none)* | `filter`, `include_xrefs` (default `true`), `offset`, `limit` (default 200) — printable strings with VAs and referencing functions. |
| `flex_list_problems` | *(none)* | `limit` (default 200) — unknown insns, unresolved indirect jumps, unproven jump tables, invalid code. Always inspect before claiming completeness. |
| `flex_search` | `kind` | `kind`: `bytes` (`"48 89 ?? 24"`), `immediate` (`value`, `width` 1/2/4/8), `text`, `symbols`, `mnemonic`, `insn` (supports `\|`, `^`, `$`, `.*`, `*`, optional `segment`), `xref_target` (`target`/`value`, optional `target_end` range, `scan_code`, `include_data_ptrs`, full ARM64 `ADRP+ADD/LDR/STR`), `data_ptrs` (`target`, `target_end` — raw, Mach-O chained-fixup & PAC pointer slots), `struct_offset` (`offset`/`value`, `access`: `all`\|`read`\|`write`\|`addr`, `include_sp`); `query`, `segment`, `limit` (default 64, max 2000). |

### Group 3 — Inspection, disassembly, CFG, IR, memory & xrefs (5 tools)

| Tool | Required args | Key optional args & purpose |
| :--- | :--- | :--- |
| `flex_inspect_function` | `target` | `include_c` (true), `include_fear` (false), `include_disasm` (false), `include_cfg` (false), `include_ir` (false), `max_chars`, `compact`, `offset`, `limit` — one-shot function dossier. |
| `flex_batch_decompile` | *(none)* | `targets`, `wave`, `all`, `only_unmapped`, `lang` (`c`\|`fear`\|`both`), `include_disasm`, `offset`, `limit` (default 32, max 128), `max_chars`, `compact`. |
| `flex_disasm` | `target` | `end_va` (range `[target, end_va)`), `len` (default full function or 128 bytes, max 65536), `annotate` (default `true` — inline ARM64 `ADRP+ADD/LDR/STR` string/symbol & cross-kext ARM64e GOT stub annotations) — disassembly with bytes, comments, targets, `target_sym`, `fileset_entry`, patch flags. |
| `flex_read_memory` | `va` | `len` (default 64, max 65536), `format` (`hex_ascii`\|`hex`\|`cstring`\|`u8_array`\|`u16_array`\|`i16_array`\|`u32_array`\|`i32_array`\|`u64_array`\|`i64_array`\|`f32_array`\|`f64_array`\|`ptr_table`\|`struct_table`), `endian` (`le`\|`be`), `decode_chained` (default `true` on Mach-O/ARM64), `stride`, `fields` — reads mapped memory with active patch overlay and Mach-O ARM64e chained-fixup/PAC pointer decoding. |
| `flex_xrefs` | *(none)* | `target`, `direction` (`both`\|`to`\|`from`\|`call_path`\|`add`), `path_from`, `path_to`, `kind` (`call`/`jump`/`read`/`write`/`offset`/`string`/`vtable`), `include_disasm`, `offset`, `limit`. |

### Group 4 — Remapping, bounds, types, comments, waves & DB (8 tools)

| Tool | Required args | Key optional args & purpose |
| :--- | :--- | :--- |
| `flex_remap_function` | `target` | `name`, `proto`, `module`, `status`, `lang` (`c`\|`blood`\|`none`), `clean_code`, `confidence` (0..100), `notes`, `var_maps` (`[{orig_name, new_name, var_type, slot_kind, stack_off, comment}]`), `comments` (`[{va, text, kind}]`). |
| `flex_batch_remap` | *(none)* | `funcs`, `syms`, `types`, `modules`, `c_headers`, `compact` — atomic multi-item remap + `.flxm` WAL commit in one call. |
| `flex_remap_symbol` | `va` | `name`, `c_type`, `blood_type`, `size`, `kind` (`data`\|`string`\|`code`\|`struct`\|`array`\|`label`\|`undefine`), `module`, `init_expr`, `op_repr` (`hex`/`dec`/`oct`/`bin`/`char`/`enum`/`stroff`/`offset`/`neg`/`inv`), `op_idx`, `struct_offset`, `notes`. |
| `flex_edit_function_bounds` | `action` | `action`: `create`\|`batch_create`\|`split`\|`merge`\|`set_end`\|`delete`\|`toggle_noreturn`; `va`, `end_va`, `name`, `functions` (`[{va, end_va?, name?}]`). |
| `flex_types` | `action` | `action`: `list`\|`add_c`\|`add_struct_field`\|`add_enum_member`\|`remove`\|`set_proto`\|`get_stack_frame`\|`set_stack_frame`\|`seed_lib`\|`field_at`; `c_src`, `blood_decl`, `name`, `field_name`, `field_type`, `offset`, `value`, `target`, `frame_size`, `vars`, `pack` (`posix`\|`darwin`\|`win32`\|`all`). |
| `flex_comment` | `action` | `action`: `set`\|`list`\|`add_bookmark`\|`list_bookmarks`; `va`, `text`, `kind` (`regular`\|`repeatable`\|`anterior`\|`posterior`\|`decompiler`), `slot` (0..9). |
| `flex_wave_plan` | *(none)* | `next_limit` (default 20) — Tarjan SCC bottom-up wave queue, coverage metrics, and next unmapped leaf functions. |
| `flex_db` | `action` | `action`: `stats`\|`attach`\|`save`\|`load`\|`compact`\|`save_flx`\|`load_flx`\|`snapshot_save`\|`snapshot_list`\|`snapshot_restore`\|`export_symbols_tsv`\|`import_symbols_tsv`\|`undo`\|`redo`; `path`, `label`, `snapshot_id`. |

### Group 5 — Code emission, Fear Mode & compiler/diff verification (3 tools)

| Tool | Required args | Key optional args & purpose |
| :--- | :--- | :--- |
| `flex_emit_project` | `out_dir`, `lang` | `lang`: `c`\|`blood`\|`raw_c`; `style`: `mapped_only` (default)\|`idiomatic`\|`blood-clean`; `single_file` (default `true` for C), `project_name` (default `'reconstructed'`). |
| `flex_fear_workspace` | `action` | `action`: `export`\|`list_modules`\|`read_module`\|`write_module`\|`check`\|`build`\|`test`; `out_dir`, `kernel_mode`, `freestanding`, `native_x64`, `exports_table`, `export_prefix`, `export_closure`, `roots`, `roots_file`, `max_funcs`, `funcs_per_mod`, `base_va`, `use_cli`, `mod_id`, `source`, `out_bin`. |
| `flex_verify_code` | `lang`, `source_path` | `lang`: `c`\|`blood`; `out_bin`, `extra_flags`, `run_diff`, `normalize_argv0` (true), `run_args`, `stdin_text`, `tests` (`[{args, stdin}]`), `timeout_ms` (5000) — compiles C/Blood and optionally runs differential execution against the loaded binary. |

### Group 6 — 7-arch smart patching & binary export (5 tools)

| Tool | Required args | Key optional args & purpose |
| :--- | :--- | :--- |
| `flex_patch_inspect` | `va` | Inspects instruction length, branch-invert/force-jump/fallthrough/ret eligibility, delay-slot warnings, current disasm & hex. |
| `flex_patch_preview` | `va`, `kind` | Dry-run without mutation (`kind`: `nop`\|`invert_branch`\|`force_jump`\|`force_fallthrough`\|`ret_zero`\|`ret_one`\|`ret_neg_one`\|`ret_imm`\|`breakpoint`\|`assemble`\|`raw_hex`\|`revert`; `asm_text`, `hex_text`, `value`, `len`). |
| `flex_patch_apply` | `va`, `kind` | Applies patch live to session overlay (updates CFG, invalidates decompiler cache, records undo, writes `.flxm` WAL). Same args as `flex_patch_preview`. |
| `flex_patch_list_revert` | `action` | `action`: `list`\|`revert`\|`revert_all`; `va`, `len`. |
| `flex_patch_export` | `out_path` | `chmod_exec` (true), `codesign_adhoc` (true on Mach-O 64) — writes patched binary to a new path (must differ from active mmap file). |

### Group 7 — FLIRT, BinDiff, debugger, micro-emulator, deobf, VM & REPL (7 tools)

| Tool | Required args | Key optional args & purpose |
| :--- | :--- | :--- |
| `flex_flirt` | `action` | `action`: `scan`\|`load_fsig`\|`save_fsig`\|`add_sig`\|`stats`; `path`, `target`, `name`, `library`, `min_conf` (0.5). |
| `flex_bindiff` | `session_a`, `session_b` | `only_changed`, `offset`, `limit` (default 200, max 2000), `include_unmatched` (true), `unmatched_limit`, `include_strings_diff`, `strings_limit`, `diff_target` (single-fn normalized hunk diff + semantic vs `__LINE__` imm audit), `include_diff`, `diff_limit`, `context_lines`, `port_names`, `min_similarity` (0.85) — full-body multi-pass patch-diffing (name, PC-normalized body hash, unique string-ref anchors, CFG + opcode prime histogram, call graph, fuzzy). |
| `flex_dbg` | `action` | `action`: `backend_info`\|`launch`\|`connect`\|`attach`\|`status`\|`process_info`\|`modules`\|`regions`\|`rebase_to_live`\|`backtrace`\|`trace_until`\|`registers`\|`read_mem`\|`write_mem`\|`bp_set`\|`bp_clear`\|`step`\|`continue`\|`halt`\|`detach`\|`snapshot_elf`\|`snapshot_flx`\|`snapshot_open`\|`apply_trace`; `host`, `port`, `backend` (`auto`\|`debugserver`\|`lldb-server`\|`gdbserver`), `disable_aslr`, `args`, `pid`, `va`, `regions`, `stop_va`, `max_steps`, `limit`, `len`, `hex_bytes`, `bp_kind` (0..4), `module_name`, `out_path`, `new_session_id`. |
| `flex_emu` | `action` | `action`: `init`\|`run`\|`step`\|`run_until`\|`regs`\|`set_reg`\|`set_sysreg`\|`map_mem`\|`read_mem`\|`write_mem`\|`add_hook`\|`stub_import`\|`checkpoint`\|`restore`\|`trace`\|`diff_memory`\|`commit_to_session`\|`close`; `entry_va`, `call_args`, `stop_va`, `max_steps`, `stop_on_self_mod`, `record_insns`, `record_hub_snaps`, `track_mem`, `reg` (GPR or ARM64 sysreg e.g. `tpidr_el1`/`s3_6_c15_c11_1`), `value`, `va`, `len`, `is_mmio`, `default_val`, `perm`, `hex_bytes`, `name`, `ret_val`, `checkpoint_id` — supports ARM64 kernel `MRS`/`MSR`/`SYS`/`TLBI`/`CAS`/LSE atomics/`LDXR`/`STXR`/PAC-strip + `call_log`/`sysreg_events`/`mmio_events`. |
| `flex_deobf` | `action` | `action`: `expr` (`expr`), `func` (`target`), `decrypt_buf` (`entry_va`, `va`, `len`, `max_steps`, `commit`) — 16-vector verified MBA/opaque-predicate simplification and emulate-decrypt back to session overlay. |
| `flex_vm` | `action` | `action`: `trace_vm`\|`detect_dispatchers`\|`cluster_handlers`\|`recover_isa`\|`recover_vcfg`\|`lift_devirt`; `entry_va`, `call_args`, `max_steps`, `func_name`, `va`. |
| `flex_repl` | `command` | Execute one or newline-separated interactive REPL commands (`info`, `funcs`, `name`, `rename`, `cmt`, `bytes`, `xrefs`, `dec`, `fear`, `search`, `strings`, `mba`, `vm`, `dbg`, `emu`, `undo`, `redo`). |

### Group 8 — Agent-velocity context, auto-map & Cross-ISA Micro-Oracle (4 tools)

| Tool | Required args | Key optional args & purpose |
| :--- | :--- | :--- |
| `flex_context_pack` | *(none)* | `target`, `targets`, `wave`, `cluster_id`, `mode` (`function`\|`cluster`\|`wave`), `depth` (1\|2), `budget_tokens` (6000, alias `max_tokens`), `include_structs` (true), `include_callers` (true), `include_callees` (true), `include_asm` (false), `include_fear` (false), `offset`, `limit` (default 10, max 32). |
| `flex_auto_map` | *(none)* | `min_confidence` (75), `dry_run` (false), `apply_structs` (true), `limit`, `wave`, `run_flirt` (true) — one-shot SCG-Oracle naming + SCTL structs + FLIRT + subsystem clustering. |
| `flex_synthesize_tests` | `func` | `max_vectors` (default 32, max 128), `harness` (`none`\|`c`\|`blood`), `ret_bits` (8/16/32/64; 0 = auto) — boundary test vector synthesis via SSA predicate mining + caller arg harvesting + I2S micro-emu feedback. |
| `flex_verify_fn` | `func` | `c_source` (alias `code`) or `object_path`, `symbol`, `max_vectors` (32..128), `check_call_log`, `check_tier0_ir` (true), `ret_void`, `ret_bits`, `check_fp_ret`, `auto_mark_verified` (true) — Cross-ISA Dual-EMU lockstep equivalence check with poison canaries. |

---

## MCP resources & prompts

### Resources (`resources/read`)
- `flex://sessions` — JSON list of all currently open sessions.
- `flex://active/overview` — active binary metadata, segment counts, and `.flxm` coverage.
- `flex://active/wave-plan` — Tarjan SCC bottom-up wave plan and next unmapped leaf functions.

### Prompts (`prompts/get`)
- `reconstruct-binary` (`binary_path`, optional `target_lang`: `"c"`\|`"blood"`) — 3-call agent workflow to reconstruct a binary into verified C or Blood.
- `patch-binary` (`binary_path`, `goal`) — inspect → preview → apply → export binary patching workflow.
