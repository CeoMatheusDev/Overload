#!/bin/sh
# Tests real SoLoud decoding/mixing through its explicitly selected offline backend.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/overload-audio.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -O1 -I "$root/ThirdParty/Sources/soloud/include" -c "$root/ThirdParty/Sources/soloud/src/audiosource/wav/stb_vorbis.c" -o "$tmp/vorbis.o"
"${CXX:-c++}" -std=c++20 -O1 -DWITH_NULL -DWITH_MINIAUDIO -ffunction-sections -fdata-sections \
  -I "$root/ThirdParty/Sources/soloud/include" -I "$root/Engine/SDKs/OvAudio/include" \
  -I "$root/Engine/SDKs/OvMaths/include" -I "$root/Engine/SDKs/OvTools/include" -I "$root/Engine/SDKs/OvDebug/include" \
  "$root/Tests/Regression/Audio.cpp" "$root"/Engine/SDKs/OvAudio/src/OvAudio/Core/*.cpp \
  "$root"/Engine/SDKs/OvAudio/src/OvAudio/Data/*.cpp "$root"/Engine/SDKs/OvAudio/src/OvAudio/Entities/*.cpp \
  "$root"/Engine/SDKs/OvAudio/src/OvAudio/Resources/*.cpp "$root"/Engine/SDKs/OvAudio/src/OvAudio/Resources/Loaders/*.cpp \
  "$root"/Engine/SDKs/OvMaths/src/OvMaths/*.cpp "$root"/Engine/SDKs/OvMaths/src/OvMaths/Internal/*.cpp \
  "$root"/Engine/SDKs/OvDebug/src/OvDebug/*.cpp "$root/Engine/SDKs/OvTools/src/OvTools/Time/Date.cpp" "$root/Engine/SDKs/OvTools/src/OvTools/Utils/SystemCalls.cpp" \
  "$root"/ThirdParty/Sources/soloud/src/core/*.cpp \
  "$root/ThirdParty/Sources/soloud/src/backend/null/soloud_null.cpp" \
  "$root/ThirdParty/Sources/soloud/src/backend/miniaudio/soloud_miniaudio.cpp" \
  "$root/ThirdParty/Sources/soloud/src/audiosource/wav/soloud_wav.cpp" \
  "$root/ThirdParty/Sources/soloud/src/audiosource/wav/dr_impl.cpp" "$tmp/vorbis.o" \
  -Wl,--gc-sections -pthread -ldl -lm -o "$tmp/test"
"$tmp/test" "$tmp" "$root/Tests/Regression/fixtures/tone.flac"
echo 'Audio decoding, mixing and source regression tests passed.'
