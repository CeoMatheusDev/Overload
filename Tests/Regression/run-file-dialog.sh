#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-dialog.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cat > "$tmp/zenity" <<'SCRIPT'
#!/bin/sh
printf '%s\n' "$@" > "$ARGS_CAPTURE"
printf '%s\n' /tmp/selected.lua
SCRIPT
chmod +x "$tmp/zenity"
export ARGS_CAPTURE="$tmp/args" MARKER="$tmp/injected" PATH="$tmp:$PATH"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -I "$root/Engine/SDKs/OvTools/include" \
  -I "$root/Engine/SDKs/OvWindowing/include" \
  "$root/Tests/Regression/FileDialog.cpp" \
  "$root/Engine/SDKs/OvWindowing/src/OvWindowing/Dialogs/FileDialog.cpp" \
  "$root/Engine/SDKs/OvWindowing/src/OvWindowing/Dialogs/OpenFileDialog.cpp" -o "$tmp/test"
"$tmp/test"
test ! -e "$MARKER"
printf '%s\n' 'File dialog regression tests passed.'
