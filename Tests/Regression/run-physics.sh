#!/bin/sh
# Builds the bundled Bullet sources and runs the physics regression test.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-physics.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
export OVERLOAD_TEST_ROOT="$root" OVERLOAD_TEST_TMP="$tmp"
python3 - <<'PY'
import glob
import os
from pathlib import Path

root = Path(os.environ['OVERLOAD_TEST_ROOT'])
tmp = Path(os.environ['OVERLOAD_TEST_TMP'])
# Make paths with spaces need escaping in the generated file.
def escape(path):
    return str(path).replace(' ', '\\ ')
sources = []
for directory in ('Dependencies/bullet3/bullet/BulletCollision',
                  'Dependencies/bullet3/bullet/BulletDynamics',
                  'Dependencies/bullet3/bullet/LinearMath',
                  'Sources/OvPhysics/src', 'Sources/OvMaths/src'):
    sources.extend(sorted((root / directory).rglob('*.cpp')))
sources.append(root / 'Tests/Regression/Physics.cpp')
includes = ('Dependencies/bullet3', 'Dependencies/bullet3/bullet',
            'Sources/OvPhysics/include', 'Sources/OvMaths/include',
            'Sources/OvDebug/include', 'Sources/OvTools/include')
with (tmp / 'Makefile').open('w') as makefile:
    makefile.write('CXXFLAGS=-std=c++20 -O0 -ffunction-sections -fdata-sections ' +
                   ' '.join('-I' + escape(root / path) for path in includes) + '\n')
    makefile.write('all: ' + escape(tmp / 'test') + '\n')
    objects = []
    for index, source in enumerate(sources):
        obj = tmp / (str(index) + '.o')
        objects.append(obj)
        makefile.write(escape(obj) + ': ' + escape(source) + '\n\t$(CXX) $(CXXFLAGS) -c "$<" -o "$@"\n')
    makefile.write(escape(tmp / 'test') + ': ' + ' '.join(map(escape, objects)) +
                   '\n\t$(CXX) -Wl,--gc-sections $^ -o "$@"\n')
PY
make -s -j "${JOBS:-2}" -f "$tmp/Makefile" CXX="${CXX:-c++}"
"$tmp/test"
printf '%s\n' 'Physics regression tests passed.'
