#!/bin/sh
# Tests real SoLoud decoding/mixing through its explicitly selected offline backend.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-audio.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -O1 -I "$root/Dependencies/soloud/include" -c "$root/Dependencies/soloud/src/audiosource/wav/stb_vorbis.c" -o "$tmp/vorbis.o"
"${CXX:-c++}" -std=c++20 -O1 -DWITH_NULL -DWITH_MINIAUDIO -ffunction-sections -fdata-sections \
  -I "$root/Dependencies/soloud/include" -I "$root/Sources/OvAudio/include" \
  -I "$root/Sources/OvMaths/include" -I "$root/Sources/OvTools/include" -I "$root/Sources/OvDebug/include" \
  "$root/Tests/Regression/Audio.cpp" "$root"/Sources/OvAudio/src/OvAudio/Core/*.cpp \
  "$root"/Sources/OvAudio/src/OvAudio/Data/*.cpp "$root"/Sources/OvAudio/src/OvAudio/Entities/*.cpp \
  "$root"/Sources/OvAudio/src/OvAudio/Resources/*.cpp "$root"/Sources/OvAudio/src/OvAudio/Resources/Loaders/*.cpp \
  "$root"/Sources/OvMaths/src/OvMaths/*.cpp "$root"/Sources/OvMaths/src/OvMaths/Internal/*.cpp \
  "$root"/Sources/OvDebug/src/OvDebug/*.cpp "$root/Sources/OvTools/src/OvTools/Time/Date.cpp" "$root/Sources/OvTools/src/OvTools/Utils/SystemCalls.cpp" \
  "$root"/Dependencies/soloud/src/core/*.cpp \
  "$root/Dependencies/soloud/src/backend/null/soloud_null.cpp" \
  "$root/Dependencies/soloud/src/backend/miniaudio/soloud_miniaudio.cpp" \
  "$root/Dependencies/soloud/src/audiosource/wav/soloud_wav.cpp" \
  "$root/Dependencies/soloud/src/audiosource/wav/dr_impl.cpp" "$tmp/vorbis.o" \
  -Wl,--gc-sections -pthread -ldl -lm -o "$tmp/test"
"$tmp/test" "$tmp" "$root/Tests/Regression/fixtures/tone.flac"
echo 'Audio decoding, mixing and source regression tests passed.'
