#!/usr/bin/env bash
set -euo pipefail

export PATH="$HOME/.blood/bin:$PATH"

# Package flex-gui into a macOS .app bundle with flex.icns generated from
# assets/icons/flex-icon-1024.svg.
#
# Usage:
#   packaging/macos/build_app.sh [--out DIR] [--icon-only] [--binary PATH] [--icns-out PATH]

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
SVG_SRC="$REPO_ROOT/assets/icons/flex-icon-1024.svg"
PLIST_SRC="$SCRIPT_DIR/Info.plist"

OUT_DIR="$REPO_ROOT/dist"
ICON_ONLY=0
BINARY_OVERRIDE=""
ICNS_OUT=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --out)      OUT_DIR="$2"; shift 2 ;;
        --icon-only) ICON_ONLY=1; shift ;;
        --binary)   BINARY_OVERRIDE="$2"; shift 2 ;;
        --icns-out) ICNS_OUT="$2"; shift 2 ;;
        -h|--help)
            sed -n '6,10p' "$0"
            exit 0
            ;;
        *)
            echo "error: unknown flag: $1" >&2
            exit 2
            ;;
    esac
done

WORK_TMP="$(mktemp -d "${TMPDIR:-/tmp}/flex-icns.XXXXXX")"
trap 'rm -rf "$WORK_TMP"' EXIT

ICONSET_DIR="$WORK_TMP/flex.iconset"
BASE_PNG="$WORK_TMP/flex-1024.png"
mkdir -p "$ICONSET_DIR"

rasterize_svg_1024() {
    local svg="$1"
    local dst="$2"
    if command -v rsvg-convert >/dev/null 2>&1; then
        echo "  rasterizer: rsvg-convert"
        rsvg-convert -w 1024 -h 1024 "$svg" -o "$dst"
        return 0
    fi
    if command -v qlmanage >/dev/null 2>&1; then
        echo "  rasterizer: qlmanage"
        local ql_dir="$WORK_TMP/ql"
        mkdir -p "$ql_dir"
        if qlmanage -t -s 1024 -o "$ql_dir" "$svg" >/dev/null 2>&1; then
            local produced="$ql_dir/$(basename "$svg").png"
            if [[ -f "$produced" ]]; then
                cp "$produced" "$dst"
                return 0
            fi
        fi
    fi
    echo "  rasterizer: pure-python fallback"
    python3 - "$dst" <<'PY'
import math, struct, sys, zlib

W = H = 1024
out_path = sys.argv[1]

# Exact Surgical Carbon & Vermilion icon geometry from assets/icons/flex-icon-1024.svg
POLYS = [
    # top blade: M204 188h636l-92 152H364L204 188z
    ([(204, 188), (840, 188), (748, 340), (364, 340)], (0xF2, 0xF2, 0xF4)),
    # stem blade: M204 266l160 152v160L204 670V266z
    ([(204, 266), (364, 418), (364, 578), (204, 670)], (0xF2, 0xF2, 0xF4)),
    # mid blade: M418 432h326l-84 144H418V432z
    ([(418, 432), (744, 432), (660, 576), (418, 576)], (0xF2, 0xF2, 0xF4)),
    # surgical vermilion honed cutting edge: M204 732l160-92v196H204V732z
    ([(204, 732), (364, 640), (364, 836), (204, 836)], (0xFF, 0x45, 0x4A)),
]

def pip(px, py, poly):
    inside = False
    j = len(poly) - 1
    for i in range(len(poly)):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if ((yi > py) != (yj > py)) and (px < (xj - xi) * (py - yi) / (yj - yi) + xi):
            inside = not inside
        j = i
    return inside

def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

rows = bytearray()
for y in range(H):
    rows.append(0)
    t_base = y / (H - 1)
    for x in range(W):
        t = t_base
        r = int(0x19 + (0x0A - 0x19) * t)
        g = int(0x19 + (0x0A - 0x19) * t)
        b = int(0x1D + (0x0C - 0x1D) * t)
        px = x + 0.5
        py = y + 0.5
        # subtle 45-deg scorelines
        if abs((x + y) - 884) <= 1:
            r = int(r * 0.95 + 0xF2 * 0.05)
            g = int(g * 0.95 + 0xF2 * 0.05)
            b = int(b * 0.95 + 0xF4 * 0.05)
        elif abs((x + y) - 1164) <= 1:
            r = int(r * 0.88 + 0xFF * 0.12)
            g = int(g * 0.88 + 0x45 * 0.12)
            b = int(b * 0.88 + 0x4A * 0.12)
        for poly, col in POLYS:
            if pip(px, py, poly):
                if col == (0xFF, 0x45, 0x4A):
                    r = int(0xFF + (0xD9 - 0xFF) * t)
                    g = int(0x6B + (0x2B - 0x6B) * t)
                    b = int(0x6F + (0x32 - 0x6F) * t)
                else:
                    r = int(0xF7 + (0xCE - 0xF7) * t)
                    g = int(0xF7 + (0xCE - 0xF7) * t)
                    b = int(0xF9 + (0xD6 - 0xF9) * t)
                break
        rows.extend((r, g, b, 255))

ihdr = struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)
idat = zlib.compress(bytes(rows), 6)
with open(out_path, "wb") as f:
    f.write(b"\x89PNG\r\n\x1a\n")
    f.write(chunk(b"IHDR", ihdr))
    f.write(chunk(b"IDAT", idat))
    f.write(chunk(b"IEND", b""))
PY
}

generate_icns() {
    local dst_icns="$1"
    echo "==> Generating flex.icns from $SVG_SRC"
    rasterize_svg_1024 "$SVG_SRC" "$BASE_PNG"

    local sizes=(16 32 128 256 512)
    for sz in "${sizes[@]}"; do
        sips -z "$sz" "$sz" "$BASE_PNG" --out "$ICONSET_DIR/icon_${sz}x${sz}.png" >/dev/null
        local sz2=$((sz * 2))
        sips -z "$sz2" "$sz2" "$BASE_PNG" --out "$ICONSET_DIR/icon_${sz}x${sz}@2x.png" >/dev/null
    done

    mkdir -p "$(dirname "$dst_icns")"
    iconutil -c icns "$ICONSET_DIR" -o "$dst_icns"
    local icns_bytes
    icns_bytes="$(wc -c < "$dst_icns" | tr -d ' ')"
    echo "  wrote $dst_icns (${icns_bytes} bytes)"
}

if [[ "$ICON_ONLY" -eq 1 ]]; then
    TARGET_ICNS="${ICNS_OUT:-$OUT_DIR/flex.icns}"
    generate_icns "$TARGET_ICNS"
    exit 0
fi

APP_DIR="$OUT_DIR/flex.app"
CONTENTS="$APP_DIR/Contents"
MACOS_DIR="$CONTENTS/MacOS"
RES_DIR="$CONTENTS/Resources"
BUILT_BIN="$WORK_TMP/flex-gui"

if [[ -n "$BINARY_OVERRIDE" ]]; then
    echo "==> Using provided binary: $BINARY_OVERRIDE"
    BIN_SRC="$BINARY_OVERRIDE"
else
    echo "==> Building flex-gui (release)"
    (cd "$REPO_ROOT" && blood build gui.main --release -o "$BUILT_BIN")
    BIN_SRC="$BUILT_BIN"
fi

rm -rf "$APP_DIR"
mkdir -p "$MACOS_DIR" "$RES_DIR"
cp "$BIN_SRC" "$MACOS_DIR/flex-gui"
chmod +x "$MACOS_DIR/flex-gui"
cp "$PLIST_SRC" "$CONTENTS/Info.plist"
generate_icns "${ICNS_OUT:-$RES_DIR/flex.icns}"
if [[ -n "$ICNS_OUT" && "$ICNS_OUT" != "$RES_DIR/flex.icns" ]]; then
    cp "$ICNS_OUT" "$RES_DIR/flex.icns"
fi

if command -v plutil >/dev/null 2>&1; then
    echo "==> Validating Info.plist"
    plutil -lint "$CONTENTS/Info.plist"
fi

echo "==> Bundle size:"
du -sh "$APP_DIR"
ls -lh "$MACOS_DIR/flex-gui" "$RES_DIR/flex.icns" "$CONTENTS/Info.plist"

echo "==> Linked libraries (otool -L):"
otool -L "$MACOS_DIR/flex-gui"

echo "==> Built $APP_DIR"
