#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
case $(printf '%s' "${1:-Debug}" | tr '[:upper:]' '[:lower:]') in
  debug) config=Debug; lower=debug;;
  release) config=Release; lower=release;;
  publish) config=Publish; lower=publish;;
  *) echo 'Use Debug, Release, or Publish.' >&2; exit 2;;
esac
"$root/Scripts/Linux/GenerateProjects.sh" "$config"
meson compile -C "$root/Build/meson-$lower"
meson install -C "$root/Build/meson-$lower" --no-rebuild
# Do not overwrite an editor's customized layout.
if [ ! -f "$root/Build/$config/Config/layout-v2.ini" ]; then
  cp "$root/Build/$config/Config/layout.default.ini" "$root/Build/$config/Config/layout-v2.ini"
fi
# Refresh every staged editor with every available game configuration.
for editor in Debug Release Publish; do
  [ -f "$root/Build/$editor/OvEditor" ] || continue
  for game in Debug Release Publish; do
    source="$root/Build/$game/Builder/$game/OvGame"
    [ -f "$source" ] || continue
    destination="$root/Build/$editor/Builder/$game"
    mkdir -p "$destination"
    if [ "$editor" != "$game" ]; then cp -p "$source" "$destination/OvGame"; fi
  done
done
