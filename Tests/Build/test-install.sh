#!/bin/sh
# Exercise Meson's install layout using placeholder binaries, without compiling the engine.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-meson-install.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
for config in Debug Release Publish; do
  case "$config" in
    Debug) type=debug; publish=false;;
    Release) type=release; publish=false;;
    Publish) type=release; publish=true;;
  esac
  meson setup "$tmp/build-$config" "$root" --backend=ninja --prefix "$tmp/stage-$config" --buildtype "$type" -Dpublish="$publish" >/dev/null
  printf 'editor\n' > "$tmp/build-$config/OvEditor"
  printf 'game\n' > "$tmp/build-$config/OvGame"
  meson install -C "$tmp/build-$config" --no-rebuild >/dev/null
  test -f "$tmp/stage-$config/OvEditor"
  test -f "$tmp/stage-$config/Builder/$config/OvGame"
  test -d "$tmp/stage-$config/Data/Engine"
  test -d "$tmp/stage-$config/Data/Editor"
  cmp "$root/Applications/OvEditor/layout.ini" "$tmp/stage-$config/Config/layout.default.ini"
done
echo 'Meson install layout passed for Debug, Release, and Publish.'
