#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/overload-component-benchmark.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror "$root/Tests/Regression/ComponentLookupBenchmark.cpp" -o "$binary"
"$binary"
