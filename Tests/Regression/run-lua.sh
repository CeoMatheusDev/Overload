#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-lua.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

luau="$root/ThirdParty/SDKs/Luau-0.746/Source"
cxx="${CXX:-c++}"

# Prefer the static library produced by the Meson build, otherwise compile the
# Luau sources locally so the regression test stays runnable on its own.
if [ -f "$root/build/libluau.a" ]; then
  luau_lib="$root/build/libluau.a"
else
  mkdir -p "$tmp/luau"
  index=0
  for source in "$luau"/Common/src/*.cpp "$luau"/Ast/src/*.cpp "$luau"/Bytecode/src/*.cpp \
    "$luau"/Compiler/src/*.cpp "$luau"/VM/src/*.cpp; do
    "$cxx" -std=c++17 -O1 -w \
      -I "$luau/Common/include" -I "$luau/Ast/include" -I "$luau/Bytecode/include" \
      -I "$luau/Compiler/include" -I "$luau/VM/include" -I "$luau/VM/src" \
      -c "$source" -o "$tmp/luau/$index.o"
    index=$((index + 1))
  done
  ar rcs "$tmp/libluau.a" "$tmp"/luau/*.o
  luau_lib="$tmp/libluau.a"
fi

"$cxx" -std=c++20 -O2 \
  -I "$root/Engine/SDKs/OvCore/include" -I "$root/Engine/SDKs/OvMaths/include" \
  -I "$luau/Common/include" -I "$luau/Ast/include" -I "$luau/Bytecode/include" \
  -I "$luau/Compiler/include" -I "$luau/VM/include" -I "$luau/VM/src" \
  "$root/Tests/Regression/Lua.cpp" \
  "$root/Engine/SDKs/OvCore/src/OvCore/Scripting/Lua/LuauBinding.cpp" \
  "$root/Engine/SDKs/OvCore/src/OvCore/Scripting/Lua/LuaScriptCache.cpp" \
  "$root/Engine/SDKs/OvCore/src/OvCore/Scripting/Lua/Bindings/LuaMathBindings.cpp" \
  "$root"/Engine/SDKs/OvMaths/src/OvMaths/*.cpp \
  "$root"/Engine/SDKs/OvMaths/src/OvMaths/Internal/*.cpp \
  "$luau_lib" -lm -o "$tmp/test"

"$tmp/test" "$tmp" "$root/Engine/Resources/Engine/Lua"
