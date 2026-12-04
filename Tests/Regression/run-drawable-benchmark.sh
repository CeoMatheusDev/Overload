#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/overload-drawable-benchmark.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++20 -O3 -DNDEBUG -Wall -Wextra ${CXXFLAGS:-} \
  -I "$root/Sources/OvRendering/include" -I "$root/Sources/OvMaths/include" \
  -I "$root/Sources/OvDebug/include" -I "$root/Sources/OvTools/include" \
  -I "$root/Dependencies/baregl/include" -I "$root/Dependencies/tracy" \
  "$root/Tests/Regression/DrawableBenchmark.cpp" -o "$binary"
"$binary"
