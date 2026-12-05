#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-frustum-benchmark.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -std=c17 -O3 -Wall -Wextra -Werror -I "$root/Engine/SDKs/OvRendering/include" -c "$root/Engine/SDKs/OvRendering/src/OvRendering/Data/FrustumC.c" -o "$tmp/frustum.o"
"${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror -I "$root/Engine/SDKs/OvRendering/include" "$root/Tests/Regression/FrustumBenchmark.cpp" "$tmp/frustum.o" -o "$tmp/benchmark"
"$tmp/benchmark"
