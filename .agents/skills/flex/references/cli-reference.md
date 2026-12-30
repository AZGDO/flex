# `flex` CLI Reference

Use the standalone `flex` binary whenever `flex-mcp` is not registered, for
shell pipelines, or for high-throughput parallel exports (`--jobs N`, byte-exact
determinism across thread counts).

- **Exit codes:** `0` ok · `1` runtime/IO or analysis error · `2` invalid usage or input.
- **Options ordering:** flags may appear before or after `FILE`, in `--flag VAL`
  or `--flag=VAL` form. Addresses accept `0x...` hex or decimal (underscores
  allowed).
- **JSON output:** pass `--json` on workbench/context/inspection commands for
  machine-readable results.

---

## Core fast-path commands

```sh
flex info FILE [--json] [--base VA] [--symbols PATH] [--pdb PATH] [--db PATH]
               [--raw --arch ARCH [--entry VA] [--be] [--hex BYTES]]

flex functions FILE [--name|--filter SUBSTR] [--wave N] [--status S]
                    [--module M] [--sort va|wave|size|callers|name]
                    [--offset N] [--limit N] [--json] [--symbols PATH]
                    [--pdb PATH] [--base VA] [--db PATH]

flex disasm FILE (--function NAME | --address VA) [--end VA | --len N]
                 [--no-annotate] [--base VA] [--symbols PATH] [--pdb PATH]
                 [--db PATH] [--json]

flex decompile FILE (--function NAME | --address VA)
                    [--lang c|blood] [--fear] [--auto-name] [--no-types]
                    [--dossier] [--addresses] [--trace] [--no-fast-fear]
                    [--legacy-arm64] [--kernel] [--native-x64] [--freestanding]
                    [--symbols PATH] [--pdb PATH] [--base VA] [--db PATH] [--json]

flex export FILE --out PATH
                 [--single-file] [--lang c|blood] [--fear] [--runnable]
                 [--auto-name] [--no-types] [--dossier] [--addresses]
                 [--jobs N] [--kernel] [--native-x64] [--freestanding]
                 [--exports-table] [--export-prefix PFX]
                 [--roots A,B,C] [--roots-file PATH] [--export-closure]
                 [--symbols PATH] [--pdb PATH] [--base VA]

flex bench FILE [--jobs N] [--repeat N] [--addresses] [--base VA] [--json]
```

## Smart context, auto-map & verification oracle commands

```sh
flex context FILE FUNC_OR_VA [--depth N] [--budget N] [--no-types] [--base VA] [--json]

flex auto-map FILE [--min-confidence N] [--limit N] [--no-types] [--base VA] [--json]

flex synth-tests FILE FUNC_OR_VA [--max-vectors N] [--harness c|blood|none]
                                 [--out PATH] [--max-steps N] [--ret-bits N] [--json]

flex verify-fn FILE FUNC_OR_VA (--c FILE | --obj FILE) [--symbol NAME]
                               [--max-vectors N] [--max-steps N]
                               [--check-call-log] [--check-ir] [--check-fp-ret]
                               [--ret-void] [--ret-bits N] [--json]

flex verify SOURCE_PATH [ORIG_BIN] [--lang c|blood] [--run-diff] [--json]
```

## Exploration & inspection commands

```sh
flex open-raw [FILE | --hex BYTES] --arch ARCH [--base VA] [--entry VA]
              [--be | --le] [--db PATH] [--flx PATH] [--json]

flex rebase FILE --new-base VA [--db PATH] [--flx PATH] [--raw --arch ARCH] [--json]

flex segments FILE [--base VA] [--raw --arch ARCH] [--json]

flex imports-exports FILE [--kind both|imports|exports] [--filter SUBSTR]
                          [--limit N] [--base VA] [--json]
# Aliases: `flex imports FILE ...` and `flex exports FILE ...`

flex strings FILE [--filter|--query SUBSTR] [--no-xrefs]
                  [--offset N] [--limit N] [--json]

flex problems FILE [--limit N] [--base VA] [--json]

flex search FILE [PATTERN] [--kind bytes|immediate|text|symbols|mnemonic|insn|xref_target|data_ptrs|struct_offset]
                           [--query|--pattern S] [--value N] [--target VA]
                           [--target-end VA] [--offset OFF] [--access all|read|write|addr]
                           [--segment SUBSTR] [--include-sp] [--no-data-ptrs]
                           [--width 1|2|4|8] [--limit N] [--json]

flex read-mem FILE --va VA|SYM [--len N]
                   [--format hex_ascii|hex|cstring|u32_array|i32_array|u64_array|ptr_table|struct_table|f32_array|f64_array]
                   [--stride N] [--no-chained] [--base VA] [--json]

flex xrefs FILE --target VA|SYM [--direction both|to|from|add|call_path]
                [--from VA|SYM] [--to VA|SYM] [--kind K] [--db PATH] [--json]

flex inspect FILE --target|--function|--address VA|SYM
                  [--no-c] [--fear] [--disasm] [--cfg] [--ir] [--json]
                  [--db PATH] [--symbols PATH] [--pdb PATH] [--base VA]

flex batch-decompile FILE [--targets A,B | --wave N] [--lang c|blood|both]
                          [--disasm] [--only-unmapped] [--limit N]
                          [--db PATH] [--json]
```

## Remapping, types, database & project emission

```sh
flex remap FILE --target VA|SYM [--name NEW] [--proto C_DECL] [--module MOD]
                [--status unmapped|in_progress|analyzed|mapped|verified]
                [--confidence N] [--clean-code CODE | --clean-code-file PATH]
                [--notes TEXT] [--db PATH] [--json]

flex remap-sym FILE --va VA --name NEW [--kind K] [--c-type T] [--blood-type T]
                    [--module M] [--notes TEXT] [--db PATH] [--json]

flex batch-remap FILE --in JSON_PATH [--db PATH] [--json]

flex bounds <create|split|merge|set_end|delete|toggle_noreturn> FILE
            --va VA [--end-va VA] [--db PATH] [--json]

flex types <list|add-c|add-struct-field|add-enum-member|remove|set-proto|get-stack-frame|set-stack-frame|seed-lib|field-at>
           FILE [OPTIONS] [--db PATH] [--json]

flex comment <list|set|list-bookmarks|add-bookmark|set-op-repr|define-code|define-data|define-string|undefine>
             FILE [--va VA] [--text S] [--kind K] [--db PATH] [--json]
# Alias: `flex bookmark ...`

flex wave-plan FILE [--wave N] [--only-unmapped] [--limit N] [--db PATH] [--json]

flex db <stats|attach|save|load|compact|save-flx|load-flx|snapshot-save|snapshot-list|snapshot-restore|export-symbols-tsv|import-symbols-tsv|undo|redo>
        FILE [--db PATH] [--path PATH] [--label L] [--snapshot-id ID] [--json]

flex emit-project FILE --out DIR [--lang c|blood] [--modular]
                       [--project-name NAME] [--db PATH] [--json]

flex fear <export|list-modules|read-module|write-module|check|build|test>
          [FILE] --out DIR [OPTIONS]
```

## Smart patching, signatures, BinDiff, dynamic, deobf, VM & REPL

```sh
flex patch <inspect|preview|apply|list|revert|export> FILE [OPTIONS]
  # kinds: nop, invert_branch, force_jump, force_fallthrough, ret_zero,
  #        ret_one, ret_neg_one, ret_imm, breakpoint, assemble, raw_hex, revert
  # preview/apply: --va VA|SYM --kind K [--asm TEXT | --hex-text BYTES | --value N | --len N]
  # apply/export:  [--db PATH] [--out PATH] [--no-chmod] [--no-codesign] [--json]

flex flirt <stats|scan|load-fsig|save-fsig|add-sig> FILE
           [--path FSIG] [--target VA|SYM] [--name N] [--library L]
           [--min-conf F] [--db PATH] [--json]

flex bindiff FILE_A FILE_B [--only-changed] [--unmatched] [--strings-diff]
                           [--diff-target VA|SYM] [--include-diff] [--diff-limit N]
                           [--context N] [--db-a PATH] [--db-b PATH] [--port-names]
                           [--min-similarity 0.85] [--offset N] [--limit 200] [--json]

flex dbg <backend-info|launch|attach|connect> [FILE]
         [--host H] [--port P] [--backend auto|debugserver|lldb-server|gdbserver]
         [--pid PID] [--no-aslr] [--bp VA] [--stop-va VA] [--max-steps N]
         [--read-mem VA[:LEN]] [--snapshot-elf PATH] [--snapshot-flx PATH] [--json]

flex emu <run|step|run-until|regs|read-mem|trace|diff-memory|commit> FILE
         [--entry VA|SYM] [--arg V] [--stop-va VA] [--max-steps N]
         [--stop-on-self-mod] [--set-reg REG:VAL] [--set-sysreg SYSREG:VAL]
         [--map-mem VA:LEN[:mmio[:DEFAULT]]] [--write-mem VA:HEX]
         [--hook VA[:TAG]] [--stub-import VA:NAME[:RET]]
         [--va VA --len N] [--db PATH] [--out PATCHED_BIN] [--json]

flex deobf expr EXPR [--json]
flex deobf func FILE --target VA|SYM [--db PATH] [--json]
flex deobf decrypt-buf FILE [--entry VA|SYM] [--va VA] [--len N]
                       [--max-steps N] [--no-commit] [--db PATH]
                       [--out PATCHED] [--json]

flex vm <detect-dispatchers|trace-vm|cluster-handlers|recover-isa|recover-vcfg|lift-devirt>
        FILE [--entry VA|SYM] [--arg V] [--max-steps N]
        [--func-name N] [--va VA] [--db PATH] [--json]

flex repl FILE [--db PATH] [--flx PATH] [--base VA] [--raw --arch ARCH]
flex rpc  FILE [--db PATH] [--flx PATH] [--base VA] [--raw --arch ARCH]
```

## External symbol sidecar (`--symbols PATH`)

Tab-separated UTF-8 file; blank lines and `#` comments are skipped. A header
row (non-numeric column 0, including Chromium `tesla_va\tsymbol\tfile\tline`)
is auto-detected.

```tsv
0x100001000	init_engine	src/engine.c	14
0x100001180	decode_packet	src/net.c	82
```

Use `--symbols` to import names recovered from REA (e.g. Go/Rust/IL2CPP/DWARF
maps) or crash dumps directly into `flex` CLI runs, or import into a persistent
session via `flex_db(action="import_symbols_tsv", path=...)`.
