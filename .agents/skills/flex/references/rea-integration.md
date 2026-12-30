# Using `flex` in Conjunction with REA (`reverse-engineer-anything`)

When both [REA (`morluto/rea`)](https://github.com/morluto/rea) and
[`flex` (`AZGDO/flex`)](https://github.com/AZGDO/flex) are installed, **always
prefer `flex` first as the default primary native binary engine**, and use REA
for outer containers, non-native runtimes, runtime captures, and target-free
audits.

- **`flex` (default primary native engine)** owns **all supported native binary
  work**: disassembly, SCTL typed-C and Fear Mode Blood decompilation,
  token-budgeted semantic dossiers (`flex_context_pack`), functions/strings/
  imports/exports/xrefs/segments/memory inspection, Cross-ISA Dual-EMU
  equivalence verification (`flex_verify_fn`), 7-arch smart patching, CPU
  micro-emulation, MBA deobfuscation, VM devirtualization, structural BinDiff,
  FLIRT, and live GDB RSP / `debugserver` snapshot analysis.
- **REA (complementary container, app-layer & runtime engine)** owns **outer
  container/package extraction, non-native runtimes (JS/JVM/.NET/DEX),
  structured Evidence bundles, target-free container audits, browser/Electron/
  Frida runtime observation, and AgentEnv building** — plus native fallback
  ONLY when the user explicitly requests Ghidra/Hopper/IDA/Binary Ninja/Kuna
  or the target ISA/format is outside `flex`'s 7 architectures.

## Critical integration rules

> 1. **Prefer `flex` over REA's native providers by default.** Never open a
>    `flex`-supported ELF/PE/Mach-O/raw binary in REA's `open_binary`
>    (Ghidra, Hopper, IDA, Binary Ninja, Kuna) unless the user explicitly asks
>    for that provider or the target ISA/format is unsupported by `flex`.
> 2. **Do NOT pass `provider_id: "flex"` to REA's `open_binary`.**
>    REA's native provider adapter only recognizes REA's built-in providers
>    (`ghidra`, `hopper`, `ida`, `binja`, `kuna`). Call `flex_*` tools from the
>    separate `flex` MCP server (`flex-mcp`) or run the `flex` CLI directly.

## Target routing matrix (REA vs `flex`)

| Target / Question | Primary Tool | Companion Tool | Why |
| :--- | :--- | :--- | :--- |
| Electron / ASAR / JS bundle | **REA** (`analyze_javascript_application`, `inspect_artifact`) | **`flex`** for extracted `.node` native addons | REA parses ASAR/JS graphs; `flex` decompiles native C/C++/Rust `.node` shared libs |
| macOS `.app` bundle | **REA** (`open_bundle_resources`, `inspect_plist`, `decode_interface_builder`, `inspect_signature`) | **`flex`** on `Contents/MacOS/<exec>` and embedded `.dylib`/frameworks | REA reads Apple resources & entitlements; `flex` decodes Mach-O 64/ARM64e + ObjC classes/ivars + SCTL C |
| Android `.apk` | **REA** (`inspect_android_package`, `inspect_apk_signature`, `extract_artifact`) | **`flex`** on extracted `lib/<abi>/*.so` JNI libraries | REA maps DEX/Manifest/Java; `flex` handles ARM64/ARM32/x86-64/x86-32 JNI `.so` fast |
| PyInstaller / Bun / Deno standalone | **REA** (`open_binary` + `inspect_artifact` + `extract_artifact`) | **`flex`** on native C extensions (`.pyd`/`.so`) or custom loaders | REA peels the application layer; `flex` decompiles native extensions |
| .NET managed assembly / NativeAOT | **REA** (`inspect_managed_artifact`, `inspect_baml`, `recover_protobuf_descriptors`) | **`flex`** for native P/Invoke DLLs or NativeAOT PE/ELF disassembly | REA owns IL/BAML/Protobuf; `flex` provides fast native x86-64/ARM64 disassembly & emulation |
| UEFI / ESP / romfs / ext4 / EROFS firmware | **REA** (`inspect_uefi_firmware`, `extract_uefi_firmware`, `inspect_artifact`, `extract_artifact`) | **`flex`** (`flex_open` for PE/TE/ELF drivers; `flex_open_raw` for raw ROM/shellcode) | REA maps firmware volumes/partitions safely; `flex` lifts x86/ARM/RISC-V/MIPS/SPARC code |
| Standalone native binary (ELF/PE/Mach-O) | **`flex` (ALWAYS first)** (`flex_open` → `flex_auto_map` → `flex_context_pack`) | **REA** target-free inspectors only if requested (`inspect_binary_hardening`, `inspect_pe_certificates`, `inspect_pe_load_config`, `inspect_elf_dependencies`, `inspect_yara_matches`, `audit_release_exposure`) | `flex` gives instant cold-start disassembly/decompilation with zero JVM/provider setup; avoid launching Ghidra/Hopper/IDA/Kuna by default |
| Cross-version native release diff | **`flex` (ALWAYS first)** (`flex_bindiff` + `flex_context_pack`) | **REA** (`match_native_functions` + `find_changed_behavior`) only if REA Evidence comparison is explicitly requested | `flex_bindiff` performs 4-pass structural matching and ports names across sessions immediately |
| Packed, obfuscated, or VM-protected binary | **`flex`** (`flex_emu` CoW unpack, `flex_deobf` MBA, `flex_vm` devirt) | **REA** Frida/process capture if live OS runtime unpacking is required | `flex` safely micro-emulates and commits unpacked bytes to the session overlay without running host code |
| Binary modification / patching | **`flex`** (`flex_patch_inspect` → `preview` → `apply` → `export`) | **REA** `audit_release_exposure` / `inspect_signature` after export | REA is read-only static/observation; `flex` provides 7-arch smart patching with auto-NOP padding and ad-hoc codesign |
| Clean-room rewrite & equivalence check | **`flex`** (`flex_context_pack` → `flex_verify_fn` / `flex_synthesize_tests` / `flex_verify_code`) | **REA** Evidence ledger & external-oracle differential documentation | `flex_verify_fn` verifies candidate C/object rewrites in ~36 ms via Cross-ISA Dual-EMU |
| Live web / Electron / network / Frida trace | **REA** (`capture_browser_scenario`, `inspect_web_network_capture`, `inspect_pcap_capture`, Frida/process tools) | **`flex`** to reverse native crypto/protocol handlers identified from captures | REA captures live traffic/hooks; `flex` decompiles and verifies the underlying native handler |

## Handoff workflows

### 1. Container extraction in REA → Native analysis in `flex`

1. Open and inventory the outer package in REA (`open_binary` + `inspect_artifact`
   with `detail: "summary"`, or `inspect_uefi_firmware` / `inspect_desktop_application`).
2. Extract only the needed native binaries into an explicit authorized output
   directory using REA (`extract_artifact` or `extract_uefi_firmware`). Record:
   - the REA `evidence_id` of the inventory and extraction records,
   - each extracted file's `logical_path`, local absolute path, and SHA-256.
3. Open the extracted native binary in `flex`:
   - Standard executable/shared library: `flex_open(path="/abs/extracted/libfoo.so", flxm_path="/abs/work/libfoo.flxm")`
   - Raw firmware segment or flat code blob: `flex_open_raw(arch="arm32"|"arm64"|"riscv64"|"mips32"|"x86_64"|..., base_va="0x...", entry_va="0x...", path="/abs/extracted/payload.bin")`
4. Bootstrap and inspect with `flex_auto_map(min_confidence=75)` followed by
   `flex_context_pack(target=..., budget_tokens=6000)`.
5. Check `flex_list_problems` before drawing negative or exhaustive conclusions.

### 2. Porting REA-discovered metadata into `flex`

When REA recovers symbols, types, PDB paths, unwind bounds, or load addresses
(for example via `inspect_go_binary`, `inspect_rust_binary`,
`inspect_il2cpp_metadata`, `inspect_cpp_classes`, `inspect_elf_unwind_ranges`,
`inspect_pe_unwind_ranges`, `inspect_apple_ips`, or `inspect_uefi_firmware`),
feed them directly into `flex` rather than re-discovering them manually:

- **Rebase to match a crash dump, UEFI load address, or live ASLR slide:**
  - MCP: `flex_rebase(new_base="0x...")`
  - CLI: `--base 0x...` (or `flex rebase FILE --new-base 0x...`)
- **Import recovered symbol names as a TSV sidecar:**
  - Format: `va\tname` (or `va\tname\tfile\tline`; hex `0x...` or decimal VA;
    optional header row auto-detected; `#` comment lines skipped).
  - MCP: `flex_db(action="import_symbols_tsv", path="/abs/symbols.tsv")`
  - CLI: `--symbols /abs/symbols.tsv` on `info`, `functions`, `disasm`, `decompile`, `export`, `inspect`
- **Attach external Microsoft PDB:**
  - CLI: `--pdb /abs/target.pdb`
- **Import discovered function boundaries (e.g. from `.pdata`, unwind tables, or REA):**
  - MCP: `flex_edit_function_bounds(action="batch_create", functions=[{"va": "0x...", "end_va": "0x...", "name": "..."}])`
- **Import C struct/enum/prototype declarations:**
  - MCP: `flex_types(action="add_c", c_src="struct Foo { uint32_t tag; uint64_t len; };")`

### 3. Second-opinion cross-check & external equivalence oracle

Use `flex` alongside REA's Ghidra/Hopper/IDA/Kuna provider when:
- REA reports a recovered signature warning (e.g. `native_api.prototype_conflicts`
  or missing parameters on stripped binaries) — inspect the same VA in `flex`
  with `flex_inspect_function(target="0x...", include_disasm=true)` and
  `flex_context_pack(target="0x...")` to check SCTL-inferred types and caller
  `CallArgHint`s.
- You need a concrete check on a pure or self-contained routine — probe it in
  `flex_emu` (`init` → `run` / `diff_memory`) without executing the whole host
  binary.
- You reconstructed a function in C or Blood during a REA investigation — run
  `flex_verify_fn(func="0x...", c_source=...)` (or `flex verify-fn`) to
  automatically synthesize boundary vectors and verify lockstep Cross-ISA
  Dual-EMU equivalence against the original machine code.

## Shared finding ledger format

When combining REA and `flex` in one investigation, maintain a single ledger so
every claim preserves provenance and epistemic boundaries:

| Field | What to record |
| :--- | :--- |
| **Artifact identity** | Local path, SHA-256, and originating REA `evidence_id` (if extracted or inventoried by REA) |
| **Coordinate space** | Architecture, `image_base`, and `rebase_delta` (note whether VAs are file/link-time or ASLR-rebased) |
| **Location** | Exact function VA (`0x...`), instruction VA, raw symbol, and any remapped/predicted name (with confidence & provenance) |
| **Evidence class** | One of: `rea-static`, `rea-runtime`, `flex-static`, `flex-emulated`, `flex-dual-emu-verified`, `flex-live-dbg` |
| **Observation vs inference** | Separate literal bytes/disassembly/captured outputs from inferred semantics or types |
| **Limitations & unknowns** | `flex_list_problems` entries (`OP_UNKNOWN`, `OP_INDIRECT_JUMP`, unproven jump tables), truncated pages, stubbed imports, or REA residual unknowns |

## Common pitfalls to avoid

1. **Opening a `flex`-supported native binary in REA's Ghidra/Hopper/IDA/Kuna
   provider (or shelling out to `objdump`/`otool`/`strings`) by default:**
   always start with `flex` (`flex_open` / `flex_open_raw` or `flex` CLI)
   unless the user explicitly requested another engine or the ISA is unsupported
   by `flex`.
2. **Passing `provider_id: "flex"` to REA `open_binary`:** will fail because
   REA does not bundle a `flex` provider adapter. Call `flex_*` tools or the
   `flex` CLI directly.
3. **Mixing pre-ASLR and post-ASLR addresses:** if `flex_dbg(action="rebase_to_live")`
   or `flex_rebase` shifted the session base, always state `rebase_delta` before
   comparing VAs against REA static Evidence (which stays at link-time base).
4. **Treating `flex_auto_map` predictions as ground-truth symbols:** SCG-Oracle
   predictions carry `confidence` and `provenance` — cite them as inferred names,
   not original symbols from the binary's symbol table.
5. **Overwriting REA's MCP configuration:** keep `flex` registered as a distinct
   MCP server entry (`"flex"`) independent of `"rea"`, and never run `rea setup`
   to troubleshoot `flex-mcp`.
6. **Conflating emulation with live host execution:** `flex_emu` and
   `flex_verify_fn` prove equivalence under bounded vectors and stubbed imports;
   state those boundaries explicitly, just as REA requires for static and
   differential verification evidence.
7. **Leaving sessions open across target switches:** save `.flxm` state and
   close finished sessions (`flex_sessions(action="close")` and REA `close_binary`)
   so neither workbench holds stale targets or open file descriptors.
