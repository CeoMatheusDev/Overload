#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-project-test.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
set --
for dir in "$root"/Sources/*/include "$root"/Dependencies/*/include; do
  set -- "$@" "-I$dir"
done
"${CXX:-c++}" -std=c++20 -DGLFW_INCLUDE_NONE -DSOL_NO_LUA_HPP -ffunction-sections -fdata-sections \
  "$@" "-I$root/Dependencies/tracy" "-I$root/Dependencies/bullet3/bullet" \
  "$root/Tests/Regression/ProjectManagement.cpp" "$root/Sources/OvEditor/src/OvEditor/Utils/ProjectManagement.cpp" \
  -Wl,--gc-sections -o "$tmp/test"
"$tmp/test" "$tmp"
