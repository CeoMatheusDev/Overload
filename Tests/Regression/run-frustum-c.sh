#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/overload-frustum-c.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CC:-cc}" -std=c17 -O2 -Wall -Wextra -Werror -pedantic ${CFLAGS:-} -UNDEBUG \
  -I "$root/Engine/SDKs/OvRendering/include" "$root/Tests/Regression/FrustumC.c" \
  "$root/Engine/SDKs/OvRendering/src/OvRendering/Data/FrustumC.c" -lm -o "$binary"
"$binary"
