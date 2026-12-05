#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-ui.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++20 -Wall -Wextra \
  -I "$root/Applications/OvEditor/include" -I "$root/Engine/SDKs/OvUI/include" \
  -I "$root/Engine/SDKs/OvTools/include" -I "$root/ThirdParty/Sources/ImGui/include" \
  "$root/Tests/Regression/UIState.cpp" \
  "$root/ThirdParty/Sources/ImGui/src/imgui.cpp" "$root/ThirdParty/Sources/ImGui/src/imgui_draw.cpp" \
  "$root/ThirdParty/Sources/ImGui/src/imgui_tables.cpp" "$root/ThirdParty/Sources/ImGui/src/imgui_widgets.cpp" \
  -o "$tmp/test"
"$tmp/test"
printf '%s\n' 'UI state regression tests passed.'
