#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/overload-drawable-benchmark.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++20 -O3 -DNDEBUG -Wall -Wextra ${CXXFLAGS:-} \
  -I "$root/Engine/SDKs/OvRendering/include" -I "$root/Engine/SDKs/OvMaths/include" \
  -I "$root/Engine/SDKs/OvDebug/include" -I "$root/Engine/SDKs/OvTools/include" \
  -I "$root/ThirdParty/Sources/baregl/include" -I "$root/ThirdParty/Sources/tracy" \
  "$root/Tests/Regression/DrawableBenchmark.cpp" -o "$binary"
"$binary"
