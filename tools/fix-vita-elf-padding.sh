#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/build}"
PAD_FILE="$ROOT_DIR/src/pad.c"
ELF_FILE="$BUILD_DIR/streamflix_nuvita.elf"
READELF="${VITASDK:?Set VITASDK before building}/bin/arm-vita-eabi-readelf"
NEED=8192
MAX_ATTEMPTS=8

if [[ ! -f "$PAD_FILE" || ! -x "$READELF" ]]; then
    echo "Missing VitaSDK readelf or src/pad.c." >&2
    exit 1
fi

for ((attempt = 1; attempt <= MAX_ATTEMPTS; ++attempt)); do
    cmake --build "$BUILD_DIR" --target streamflix_nuvita.elf --parallel

    read -r V0 M0 V1 < <(
        "$READELF" -lW "$ELF_FILE" |
        awk '$1 == "LOAD" {
            n++;
            if (n == 1) { v0 = $3; m0 = $6; }
            if (n == 2) { v1 = $3; }
        }
        END {
            if (n < 2) exit 1;
            print v0, m0, v1;
        }'
    )

    GAP=$((V1 - (V0 + M0)))
    echo "ELF code/data segment gap: $GAP bytes; required: $NEED."

    if ((GAP >= NEED)); then
        echo "Vita ELF padding is sufficient."
        exit 0
    fi

    CURRENT="$(sed -n 's/.*streamflix_pad\[\([0-9][0-9]*\)\].*/\1/p' "$PAD_FILE")"
    if [[ -z "$CURRENT" ]]; then
        echo "Could not read streamflix_pad size." >&2
        exit 1
    fi

    DELTA=$((NEED - GAP + 64))
    DELTA=$(((DELTA + 15) / 16 * 16))
    NEW=$((CURRENT + DELTA))
    echo "Increasing streamflix_pad from $CURRENT to $NEW bytes."
    sed -i -E "s/streamflix_pad\[[0-9]+\]/streamflix_pad[$NEW]/" "$PAD_FILE"
done

echo "Unable to reserve enough SCE metadata space after $MAX_ATTEMPTS attempts." >&2
exit 1
