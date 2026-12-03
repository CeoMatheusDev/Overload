#!/bin/sh
# Test shell orchestration and packaging with a fake Meson in an isolated tree.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-build-test.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/repo/Scripts/Linux" "$tmp/bin"
cp "$root"/Scripts/Linux/*.sh "$tmp/repo/Scripts/Linux/"
printf '1.0\n' > "$tmp/repo/VERSION.txt"
cat > "$tmp/bin/meson" <<'MOCK'
#!/bin/sh
set -eu
case $1 in
  setup)
    shift
    [ "$1" != --reconfigure ] || shift
    mkdir -p "$1/meson-private"
    : > "$1/meson-private/coredata.dat";;
  compile)
    test "$2" = -C
    : > "$3/OvEditor"
    : > "$3/OvGame";;
  install)
    test "$2" = -C
    build=$3
    root=${build%/Build/meson-*}
    case "$build" in *meson-debug) cfg=Debug;; *meson-release) cfg=Release;; *meson-publish) cfg=Publish;; *) exit 1;; esac
    dest="$root/Build/$cfg"
    mkdir -p "$dest/Data/Engine" "$dest/Data/Editor" "$dest/Config" "$dest/Builder/$cfg"
    printf 'default' > "$dest/Config/layout.default.ini"
    printf 'editor %s' "$cfg" > "$dest/OvEditor"
    printf 'game %s' "$cfg" > "$dest/Builder/$cfg/OvGame";;
  *) exit 1;;
esac
MOCK
chmod +x "$tmp/bin/meson"
PATH="$tmp/bin:$PATH"; export PATH
"$tmp/repo/Scripts/Linux/Build.sh" Debug
printf 'custom' > "$tmp/repo/Build/Debug/Config/layout-v2.ini"
"$tmp/repo/Scripts/Linux/MakeReleaseBuild.sh" --no-open
for editor in Debug Release Publish; do
  for game in Debug Release Publish; do
    test "$(cat "$tmp/repo/Build/$editor/Builder/$game/OvGame")" = "game $game"
  done
done
test "$(cat "$tmp/repo/Build/Debug/Config/layout-v2.ini")" = custom
archive="$tmp/repo/Releases/Overload-1.0-linux_x64.tar.gz"
tar -tzf "$archive" > "$tmp/contents"
grep -q '^Overload-1.0-linux_x64/Builder/Debug/OvGame$' "$tmp/contents"
grep -q '^Overload-1.0-linux_x64/Builder/Release/OvGame$' "$tmp/contents"
grep -q '^Overload-1.0-linux_x64/Builder/Publish/OvGame$' "$tmp/contents"
echo 'Build orchestration and release packaging passed.'
