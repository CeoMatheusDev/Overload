#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/overload-utilities.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -I "$root/Engine/SDKs/OvTools/include" \
  "$root/Tests/Regression/Utilities.cpp" \
  "$root/Engine/SDKs/OvTools/src/OvTools/Utils/PathParser.cpp" \
  "$root/Engine/SDKs/OvTools/src/OvTools/Utils/SizeConverter.cpp" -o "$binary"
"$binary"
printf '%s\n' 'Utility regression tests passed.'
