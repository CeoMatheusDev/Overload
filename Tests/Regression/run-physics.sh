#!/bin/sh
# Builds the bundled Bullet sources and runs the physics regression test.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-physics.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
export OVERLOAD_TEST_ROOT="$root" OVERLOAD_TEST_TMP="$tmp"
find "$root/Dependencies/bullet3/bullet/BulletCollision" \
     "$root/Dependencies/bullet3/bullet/BulletDynamics" \
     "$root/Dependencies/bullet3/bullet/LinearMath" \
     "$root/Sources/OvPhysics/src" "$root/Sources/OvMaths/src" \
     "$root/Tests/Regression/Physics.cpp" -name '*.cpp' -print0 |
  xargs -0 -n 1 -P "${JOBS:-2}" sh -c '
    output=$(mktemp "$OVERLOAD_TEST_TMP/obj.XXXXXX.o")
    "${CXX:-c++}" -std=c++20 -O0 -ffunction-sections -fdata-sections \
      -I "$OVERLOAD_TEST_ROOT/Dependencies/bullet3" -I "$OVERLOAD_TEST_ROOT/Dependencies/bullet3/bullet" \
      -I "$OVERLOAD_TEST_ROOT/Sources/OvPhysics/include" -I "$OVERLOAD_TEST_ROOT/Sources/OvMaths/include" \
      -I "$OVERLOAD_TEST_ROOT/Sources/OvDebug/include" -I "$OVERLOAD_TEST_ROOT/Sources/OvTools/include" \
      -c "$1" -o "$output"
  ' sh
"${CXX:-c++}" -Wl,--gc-sections "$tmp"/*.o -o "$tmp/test"
"$tmp/test"
printf '%s\n' 'Physics regression tests passed.'
