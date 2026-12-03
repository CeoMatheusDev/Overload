#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
for config in Debug Release Publish; do "$root/Scripts/Linux/Build.sh" "$config"; done
version=$(cat "$root/VERSION.txt")
name="Overload-$version-linux_x64"
mkdir -p "$root/Releases"
tar -C "$root/Build" --transform "s,^Publish,$name," -czf "$root/Releases/$name.tar.gz" Publish
echo "Archive created: Releases/$name.tar.gz"
