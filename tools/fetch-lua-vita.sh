#!/bin/sh
set -eu

ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
DEPS="$ROOT/build/deps"
LUA_DIR="$DEPS/lua-src"
LUA_COMMIT="6e22fedb74cf0c9b6656e9fce8b7331db847c605"

mkdir -p "$DEPS"
if [ ! -d "$LUA_DIR/.git" ]; then
    rm -rf "$LUA_DIR"
    git clone --filter=blob:none https://github.com/lua/lua.git "$LUA_DIR"
fi
git -C "$LUA_DIR" fetch --depth 1 origin "$LUA_COMMIT"
git -C "$LUA_DIR" checkout --detach "$LUA_COMMIT"
test "$(git -C "$LUA_DIR" rev-parse HEAD)" = "$LUA_COMMIT"
printf '%s\n' "Lua 5.4.8 pinned source ready: $LUA_COMMIT"
