#!/usr/bin/env bash
# Builds and runs the headless test of the asset database and the build pipeline.
# Usage: Tests/CoreSystems/run.sh [compiler]
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
CXX="${1:-g++}"
OUT="${SCRIPT_DIR}/build/core_systems_test"

mkdir -p "$(dirname "${OUT}")"

# The engine uses <format>. Old standard libraries (libstdc++ 12) do not ship it,
# so a minimal shim is used when the header is missing.
EXTRA_INCLUDES=()
if ! echo '#include <format>' | "$CXX" -std=c++20 -x c++ -fsyntax-only - >/dev/null 2>&1; then
	echo "[info] <format> is not available with ${CXX}, using Tests/CoreSystems/compat"
	EXTRA_INCLUDES+=("-I${SCRIPT_DIR}/compat")
fi

"$CXX" -std=c++20 -O1 -g \
	-DOVERLOAD_VERSION='"0.0.0"' \
	-I"${ROOT}" \
	-I"${ROOT}/Dependencies/tinyxml2/include" \
	-I"${ROOT}/Dependencies/ImGui/include" \
	-I"${ROOT}/Sources/OvCore/include" \
	-I"${ROOT}/Sources/OvTools/include" \
	-I"${ROOT}/Sources/OvDebug/include" \
	-I"${ROOT}/Sources/OvMaths/include" \
	-I"${ROOT}/Sources/OvUI/include" \
	"${SCRIPT_DIR}/main.cpp" \
	"${ROOT}"/Sources/OvCore/src/OvCore/AssetSystem/*.cpp \
	"${ROOT}"/Sources/OvCore/src/OvCore/BuildSystem/*.cpp \
	"${ROOT}"/Sources/OvDebug/src/OvDebug/*.cpp \
	"${ROOT}/Sources/OvTools/src/OvTools/Filesystem/IniFile.cpp" \
	"${ROOT}"/Sources/OvTools/src/OvTools/Time/*.cpp \
	"${ROOT}/Sources/OvTools/src/OvTools/Utils/String.cpp" \
	"${ROOT}/Sources/OvTools/src/OvTools/Utils/PathParser.cpp" \
	"${ROOT}/Sources/OvTools/src/OvTools/Utils/SystemCalls.cpp" \
	"${ROOT}/Sources/OvTools/src/OvTools/Utils/SizeConverter.cpp" \
	"${ROOT}/Sources/OvTools/src/OvTools/Utils/Random.cpp" \
	"${ROOT}/Dependencies/tinyxml2/src/tinyxml2.cpp" \
	"${EXTRA_INCLUDES[@]}" \
	-o "${OUT}" -lpthread -ldl

"${OUT}"
