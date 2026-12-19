#!/usr/bin/env sh
set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
cd "$SCRIPT_DIR"

ZIG="${ZIG:-zig}"
OUT="build/datanro"
DEBUG=0

for arg in "$@"; do
    case "$arg" in
        --debug)
            DEBUG=1
            ;;
        *)
            OUT="$arg"
            ;;
    esac
done

if ! command -v "$ZIG" >/dev/null 2>&1; then
    echo "Error: zig not found ($ZIG)" >&2
    exit 1
fi

SOURCES="$(find src libs -type f -name '*.cpp' | sort)"
if [ -z "$SOURCES" ]; then
    echo "Error: no .cpp files found under src/ or libs/" >&2
    exit 1
fi

OUT_DIR="$(dirname "$OUT")"
mkdir -p "$OUT_DIR"

OPT_FLAGS="-Os -s"
if [ "$DEBUG" -eq 1 ]; then
    OPT_FLAGS="-O0 -g"
fi

echo "Building $OUT using $("$ZIG" version)..."
# shellcheck disable=SC2086
"$ZIG" c++ \
    -target mips-linux-musleabi \
    -mcpu=mips32r2 \
    -msoft-float \
    -static \
    -std=c++17 \
    -Wall \
    -Wextra \
    -I src \
    -I libs \
    $OPT_FLAGS \
    $SOURCES \
    -o "$OUT"

echo "OK: $OUT ($(wc -c < "$OUT" | tr -d ' ') bytes)"
