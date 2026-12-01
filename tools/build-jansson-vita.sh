#!/usr/bin/env bash
set -euo pipefail

version="2.15.1"
archive_sha256="0c7114dc0b2d22a670724a1f95922029d7077c19dbf79a584cb8084d2f267f2f"
repo_root="$(cd "$(dirname "$0")/.." && pwd)"
prefix="${SF_JANSSON_VITA_ROOT:-$repo_root/build/deps/jansson-vita}"
work="$(mktemp -d "${TMPDIR:-/tmp}/streamflix-jansson.XXXXXX")"
trap 'rm -rf "$work"' EXIT

: "${VITASDK:?Set VITASDK to the VitaSDK installation directory}"
test -x "$VITASDK/bin/arm-vita-eabi-gcc"
test -f "$VITASDK/share/vita.toolchain.cmake"

archive="$work/jansson-$version.tar.gz"
curl --fail --location --retry 3 --max-time 300 \
  "https://github.com/akheron/jansson/releases/download/v$version/jansson-$version.tar.gz" \
  --output "$archive"
printf '%s  %s\n' "$archive_sha256" "$archive" | sha256sum --check -

tar -xzf "$archive" -C "$work"
source_dir="$work/jansson-$version"

# Vita's SELF converter cannot encode the PIC relocations emitted by the
# upstream default Jansson target. Keep the static Vita archive non-PIC.
if ! grep -Fq 'POSITION_INDEPENDENT_CODE true' "$source_dir/CMakeLists.txt"; then
  echo "Unexpected Jansson CMakeLists.txt; refusing an unreviewed patch" >&2
  exit 1
fi
sed -i 's/POSITION_INDEPENDENT_CODE true/POSITION_INDEPENDENT_CODE false/' \
  "$source_dir/CMakeLists.txt"

cmake -S "$source_dir" -B "$work/build" \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$prefix" \
  -DJANSSON_BUILD_SHARED_LIBS=OFF \
  -DJANSSON_BUILD_DOCS=OFF \
  -DJANSSON_EXAMPLES=OFF \
  -DJANSSON_WITHOUT_TESTS=ON \
  -DUSE_URANDOM=OFF

cmake --build "$work/build" --parallel
cmake --install "$work/build"
install -m 0644 "$source_dir/LICENSE" "$prefix/LICENSE"

relocations="$("$VITASDK/bin/arm-vita-eabi-readelf" -r "$prefix/lib/libjansson.a")"
if printf '%s\n' "$relocations" | grep -Eq 'R_ARM_BASE_PREL|R_ARM_GOT_BREL'; then
  echo "Jansson archive still contains Vita-incompatible PIC relocations" >&2
  exit 1
fi

echo "Jansson $version Vita archive ready: $prefix"
