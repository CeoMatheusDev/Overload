#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
case $(printf '%s' "${1:-Debug}" | tr '[:upper:]' '[:lower:]') in
  debug) config=Debug; buildtype=debug; publish=false;;
  release) config=Release; buildtype=release; publish=false;;
  publish) config=Publish; buildtype=release; publish=true;;
  *) echo 'Use Debug, Release, or Publish.' >&2; exit 2;;
esac
build="$root/Build/meson-$(printf '%s' "$config" | tr '[:upper:]' '[:lower:]')"
if [ -f "$build/meson-private/coredata.dat" ]; then
  meson setup --reconfigure "$build" "$root" --backend=ninja --prefix "$root/Build/$config" --buildtype "$buildtype" -Dpublish="$publish"
else
  meson setup "$build" "$root" --backend=ninja --prefix "$root/Build/$config" --buildtype "$buildtype" -Dpublish="$publish"
fi
