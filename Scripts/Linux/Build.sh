#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
config=${1:-Debug}
exec python3 "$root/build-aux/build.py" build "$config"
