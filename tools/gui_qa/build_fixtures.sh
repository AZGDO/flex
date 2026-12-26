#!/usr/bin/env bash
set -euo pipefail

# Build real macOS arm64 & x86-64 Mach-O QA fixtures for flex / flex-gui.
# Outputs stay outside git in /tmp/flex_qa_fixtures by default.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUT_DIR="${1:-${FLEX_QA_FIXTURES:-/tmp/flex_qa_fixtures}}"
CFLAGS_COMMON="-std=c11 -Wall -Wextra -Werror"

mkdir -p "$OUT_DIR"

echo "==> Building flex QA fixtures into: $OUT_DIR"

compile() {
    local src="$1"
    local out="$2"
    shift 2
    echo "  clang $* $src -> $out"
    clang $CFLAGS_COMMON "$@" "$SCRIPT_DIR/$src" -o "$OUT_DIR/$out"
}

# Native Apple Silicon (arm64) Mach-O fixtures at -O1 and -O2
compile sample_target.c sample_target_arm64_O1 -arch arm64 -O1
compile sample_target.c sample_target_arm64_O2 -arch arm64 -O2
compile switch_500.c    switch_500_arm64_O1    -arch arm64 -O1
compile switch_500.c    switch_500_arm64_O2    -arch arm64 -O2

# Cross-compiled x86-64 Mach-O fixtures at -O2 (Apple clang supports -arch x86_64 natively)
compile sample_target.c sample_target_x86_64_O2 -arch x86_64 -O2
compile switch_500.c    switch_500_x86_64_O2    -arch x86_64 -O2

echo "==> Fixture summary:"
for f in \
    sample_target_arm64_O1 \
    sample_target_arm64_O2 \
    sample_target_x86_64_O2 \
    switch_500_arm64_O1 \
    switch_500_arm64_O2 \
    switch_500_x86_64_O2; do
    printf "  %-28s %8s bytes  %s\n" \
        "$f" \
        "$(wc -c < "$OUT_DIR/$f" | tr -d ' ')" \
        "$(file -b "$OUT_DIR/$f")"
done

echo "==> Running native arm64 fixture smoke checks:"
"$OUT_DIR/sample_target_arm64_O2"
"$OUT_DIR/switch_500_arm64_O2"
