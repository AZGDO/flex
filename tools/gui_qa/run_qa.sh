#!/usr/bin/env bash
set -euo pipefail

export PATH="$HOME/.blood/bin:$PATH"

# Automated QA runner for flex and flex-gui:
#   1. Full workspace `blood check` & `blood test`
#   2. `cli` zero-GUI/zero-FFI release build, size, `otool -L`, and 1T==10T fixture determinism
#   3. `flex-gui` release build + headless Metal PNG matrix (13 scenes x Dark/Light x 1440x900 & 760x700)
#   4. `cocos` SVG brand check (`brand_library.py check-svg assets/icons/*.svg`)
#
# Usage:
#   tools/gui_qa/run_qa.sh [options]
#     --out-dir DIR     Output directory for built binaries, exports, and PNGs (default: /tmp/flex_qa_run)
#     --fixtures DIR    Fixture directory (default: /tmp/flex_qa_fixtures)
#     --cli-bin PATH    Use an existing flex-cli binary instead of building
#     --gui-bin PATH    Use an existing flex-gui binary instead of building
#     --skip-tests      Skip step 1 (blood check & blood test)
#     --skip-cli        Skip step 2 (cli build, otool -L, determinism)
#     --skip-gui        Skip step 3 (flex-gui build & headless Metal PNG matrix)
#     --skip-svg        Skip step 4 (brand_library.py check-svg)

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BRAND_TOOL="/Users/azgd0/.gemini/config/skills/cocos/scripts/brand_library.py"

OUT_DIR="/tmp/flex_qa_run"
FIXTURES_DIR="/tmp/flex_qa_fixtures"
CLI_BIN=""
GUI_BIN=""
SKIP_TESTS=0
SKIP_CLI=0
SKIP_GUI=0
SKIP_SVG=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --out-dir)    OUT_DIR="$2"; shift 2 ;;
        --fixtures)   FIXTURES_DIR="$2"; shift 2 ;;
        --cli-bin)    CLI_BIN="$2"; shift 2 ;;
        --gui-bin)    GUI_BIN="$2"; shift 2 ;;
        --skip-tests) SKIP_TESTS=1; shift ;;
        --skip-cli)   SKIP_CLI=1; shift ;;
        --skip-gui)   SKIP_GUI=1; shift ;;
        --skip-svg)   SKIP_SVG=1; shift ;;
        -h|--help)
            sed -n '6,21p' "$0"
            exit 0
            ;;
        *)
            echo "error: unknown flag: $1" >&2
            exit 2
            ;;
    esac
done

mkdir -p "$OUT_DIR"

ensure_fixtures() {
    if [[ ! -x "$FIXTURES_DIR/sample_target_arm64_O2" || ! -x "$FIXTURES_DIR/switch_500_arm64_O2" || ! -x "$FIXTURES_DIR/sample_target_x86_64_O2" ]]; then
        "$SCRIPT_DIR/build_fixtures.sh" "$FIXTURES_DIR"
    fi
}

step_banner() {
    echo ""
    echo "================================================================"
    echo " $1"
    echo "================================================================"
}

verify_png() {
    local p="$1"
    if [[ ! -s "$p" ]]; then
        echo "  FAIL: missing or empty PNG: $p" >&2
        return 1
    fi
    python3 - "$p" <<'PY'
import sys
with open(sys.argv[1], "rb") as f:
    sig = f.read(8)
if sig != b"\x89PNG\r\n\x1a\n":
    sys.stderr.write(f"  FAIL: invalid PNG magic in {sys.argv[1]}: {sig!r}\n")
    sys.exit(1)
PY
}

# ---- Step 1: Workspace blood check & blood test ----
if [[ "$SKIP_TESTS" -eq 0 ]]; then
    step_banner "Step 1: blood check & blood test (full workspace)"
    (cd "$REPO_ROOT" && blood check)
    (cd "$REPO_ROOT" && blood test)
else
    step_banner "Step 1: skipped (--skip-tests)"
fi

# ---- Step 2: cli zero-GUI/zero-FFI release build + fixture determinism ----
if [[ "$SKIP_CLI" -eq 0 ]]; then
    step_banner "Step 2: flex CLI release build, otool -L, & 1T==10T determinism"
    ensure_fixtures
    if [[ -z "$CLI_BIN" ]]; then
        CLI_BIN="$OUT_DIR/flex-cli"
        echo "==> Building release flex-cli -> $CLI_BIN"
        (cd "$REPO_ROOT" && blood build cli.main --release --opt 3 --lto full -o "$CLI_BIN")
    else
        echo "==> Using existing flex-cli: $CLI_BIN"
    fi
    cli_bytes="$(wc -c < "$CLI_BIN" | tr -d ' ')"
    cli_mib="$(python3 -c "print(f'{$cli_bytes / (1024 * 1024):.2f}')")"
    echo "  cli size: ${cli_bytes} bytes (${cli_mib} MiB)"

    if command -v otool >/dev/null 2>&1; then
        echo "==> otool -L $CLI_BIN"
        otool_out="$(otool -L "$CLI_BIN")"
        echo "$otool_out"
        if echo "$otool_out" | grep -Eq 'AppKit|Metal|QuartzCore|CoreGraphics|CoreText|CoreVideo|Foundation|Cocoa|SwiftUI|UIKit|WebKit|libobjc'; then
            echo "FAIL: flex-cli links forbidden GUI/ObjC/Metal framework!" >&2
            exit 1
        fi
        echo "  PASS: zero GUI/Metal/ObjC frameworks linked"
    elif command -v ldd >/dev/null 2>&1; then
        echo "==> ldd $CLI_BIN"
        ldd_out="$(ldd "$CLI_BIN")"
        echo "$ldd_out"
        if echo "$ldd_out" | grep -Eqi 'libgtk|libxcb|libX11|libwayland|libGL|libvulkan|libQt'; then
            echo "FAIL: flex-cli links forbidden GUI library!" >&2
            exit 1
        fi
        echo "  PASS: zero GUI libraries linked"
    fi

    EXP_DIR="$OUT_DIR/cli_exports"
    rm -rf "$EXP_DIR" && mkdir -p "$EXP_DIR"
    for fx in sample_target_arm64_O2 sample_target_x86_64_O2 switch_500_arm64_O2 switch_500_x86_64_O2; do
        "$CLI_BIN" info "$FIXTURES_DIR/$fx" >/dev/null
        "$CLI_BIN" functions "$FIXTURES_DIR/$fx" >/dev/null
        "$CLI_BIN" export "$FIXTURES_DIR/$fx" --out "$EXP_DIR/${fx}_j1.c" --single-file --jobs 1
        "$CLI_BIN" export "$FIXTURES_DIR/$fx" --out "$EXP_DIR/${fx}_j10.c" --single-file --jobs 10
        cmp "$EXP_DIR/${fx}_j1.c" "$EXP_DIR/${fx}_j10.c"
        echo "  PASS 1T==10T: $fx ($(wc -c < "$EXP_DIR/${fx}_j1.c" | tr -d ' ') bytes)"
    done
    "$CLI_BIN" decompile "$FIXTURES_DIR/sample_target_arm64_O2" --function _dispatch_packet >/dev/null
    "$CLI_BIN" decompile "$FIXTURES_DIR/sample_target_x86_64_O2" --function _dispatch_packet >/dev/null
    echo "  PASS decompile smoke: arm64 & x86_64 _dispatch_packet"
else
    step_banner "Step 2: skipped (--skip-cli)"
fi

# ---- Step 3: flex-gui release build + headless Metal PNG matrix ----
if [[ "$SKIP_GUI" -eq 0 ]]; then
    step_banner "Step 3: flex-gui release build & headless Metal PNG matrix"
    ensure_fixtures
    if [[ -z "$GUI_BIN" ]]; then
        GUI_BIN="$OUT_DIR/flex-gui"
        echo "==> Building release flex-gui -> $GUI_BIN"
        (cd "$REPO_ROOT" && blood build gui.main --release -o "$GUI_BIN")
    else
        echo "==> Using existing flex-gui: $GUI_BIN"
    fi
    gui_bytes="$(wc -c < "$GUI_BIN" | tr -d ' ')"
    gui_mib="$(python3 -c "print(f'{$gui_bytes / (1024 * 1024):.2f}')")"
    echo "  flex-gui size: ${gui_bytes} bytes (${gui_mib} MiB)"

    SNAP_DIR="$OUT_DIR/snaps"
    rm -rf "$SNAP_DIR" && mkdir -p "$SNAP_DIR"

    SCENES=(
        startup
        empty
        analysis
        discovery
        linear_c
        cfg_minimap
        fear_studio
        hex_xrefs
        palette
        smart_patch
        menu_patch
        ida_panels
        error
    )
    SIZES=(1440x900 760x700)
    THEMES=(dark light)

    total_snaps=0
    for scene in "${SCENES[@]}"; do
        for theme in "${THEMES[@]}"; do
            for size in "${SIZES[@]}"; do
                png="$SNAP_DIR/${scene}_${theme}_${size}.png"
                args=()
                if [[ "$scene" == "cfg_minimap" ]]; then
                    args+=("$FIXTURES_DIR/switch_500_arm64_O2")
                elif [[ "$scene" != "empty" ]]; then
                    args+=("$FIXTURES_DIR/sample_target_arm64_O2")
                fi
                if [[ "$theme" == "light" ]]; then
                    args+=(--light)
                fi
                args+=(--headless --snap "$png" --scene "$scene" --size "$size")

                t0="$(python3 -c 'import time; print(int(time.time()*1000))')"
                "$GUI_BIN" "${args[@]}"
                t1="$(python3 -c 'import time; print(int(time.time()*1000))')"
                verify_png "$png"
                pbytes="$(wc -c < "$png" | tr -d ' ')"
                printf "  PASS  %-12s %-5s %-8s %7d ms  %9d bytes\n" "$scene" "$theme" "$size" "$((t1 - t0))" "$pbytes"
                total_snaps=$((total_snaps + 1))
            done
        done
    done
    echo "==> Captured $total_snaps verified PNG snapshots in $SNAP_DIR"
else
    step_banner "Step 3: skipped (--skip-gui)"
fi

# ---- Step 4: cocos SVG brand audit ----
if [[ "$SKIP_SVG" -eq 0 ]]; then
    step_banner "Step 4: cocos brand_library.py check-svg"
    if [[ ! -f "$BRAND_TOOL" ]]; then
        echo "FAIL: brand_library.py not found at $BRAND_TOOL" >&2
        exit 1
    fi
    (cd "$REPO_ROOT" && python3 "$BRAND_TOOL" check-svg assets/icons/*.svg)
else
    step_banner "Step 4: skipped (--skip-svg)"
fi

step_banner "QA COMPLETE"
