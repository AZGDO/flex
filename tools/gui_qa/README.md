# `tools/gui_qa` — Binary Corpus & Automated QA Harness

## Fixtures

- `sample_target.c`: Clean C11 program with structs (`Packet`, `RingBuf`, `ExprCursor`), enums (`PacketKind`, `ParseStatus`), string tables, bit-twiddling helpers, CRC-32 loop, packet `switch`, a 2-node mutually recursive Tarjan SCC (`scc_even_fold` ↔ `scc_odd_fold`), and a 3-node mutually recursive Tarjan SCC (`expr_eval` ↔ `expr_term` ↔ `expr_factor`).
- `switch_500.c`: 500-case `dispatch_500` switch stress fixture designed to retain hundreds of basic blocks at `-O1` and `-O2` for CFG layout and chunked `ui.canvas` renderer testing.
- `build_fixtures.sh`: Compiles both fixtures into `/tmp/flex_qa_fixtures` (gitignored if directed to `tools/gui_qa/bin`) as native `arm64` (`-O1`, `-O2`) and cross-compiled `x86_64` (`-O2`) Mach-O binaries.

## Commands

```sh
# Build all Mach-O test fixtures
tools/gui_qa/build_fixtures.sh /tmp/flex_qa_fixtures

# Run full QA pipeline (workspace tests, CLI zero-GUI & determinism, GUI PNG matrix, SVG audit)
tools/gui_qa/run_qa.sh

# Pre-Wave-2 merge mode (skip GUI matrix until gui.main implements --headless --snap)
tools/gui_qa/run_qa.sh --skip-gui
```

Never commit compiled binaries in `/tmp`, `dist/`, or `tools/gui_qa/bin/`.
