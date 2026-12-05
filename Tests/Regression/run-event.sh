#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/overload-event.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror ${CXXFLAGS:-} -I "$root/Engine/SDKs/OvTools/include" "$root/Tests/Regression/Event.cpp" -o "$binary"
"$binary"
printf '%s\n' 'Event regression tests passed.'
