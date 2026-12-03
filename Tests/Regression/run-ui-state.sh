#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-ui.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++20 -Wall -Wextra \
  -I "$root/Sources/OvEditor/include" -I "$root/Sources/OvUI/include" \
  -I "$root/Sources/OvTools/include" -I "$root/Dependencies/ImGui/include" \
  "$root/Tests/Regression/UIState.cpp" \
  "$root/Dependencies/ImGui/src/imgui.cpp" "$root/Dependencies/ImGui/src/imgui_draw.cpp" \
  "$root/Dependencies/ImGui/src/imgui_tables.cpp" "$root/Dependencies/ImGui/src/imgui_widgets.cpp" \
  -o "$tmp/test"
"$tmp/test"
printf '%s\n' 'UI state regression tests passed.'
