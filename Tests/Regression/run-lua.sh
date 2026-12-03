#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-lua.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
for source in "$root"/Dependencies/lua/src/*.c; do
  "${CC:-cc}" -std=c17 -O2 -DLUA_USE_LINUX -I "$root/Dependencies/lua/include" -c "$source" -o "$tmp/$(basename "$source" .c).o"
done
"${CXX:-c++}" -std=c++20 -O2 -DSOL_NO_LUA_HPP \
  -I "$root/Dependencies/lua/include" -I "$root/Dependencies/sol/include" -I "$root/Sources/OvCore/include" \
  -I "$root/Sources/OvMaths/include" \
  "$root/Tests/Regression/Lua.cpp" "$root/Sources/OvCore/src/OvCore/Scripting/Lua/LuaScriptCache.cpp" \
  "$root/Sources/OvCore/src/OvCore/Scripting/Lua/Bindings/LuaMathBindings.cpp" \
  "$root"/Sources/OvMaths/src/OvMaths/*.cpp "$root"/Sources/OvMaths/src/OvMaths/Internal/*.cpp "$tmp"/*.o -lm -ldl -o "$tmp/test"
"$tmp/test" "$tmp" "$root/Resources/Engine/Lua"
