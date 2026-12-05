#!/bin/bash
# Syntax-checks translation units without linking (no PhysX/GLFW needed).
# Usage: syntax_check.sh <source files...>
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"

INC=(
  -IEngine/SDKs/OvAudio/include -IEngine/SDKs/OvCore/include -IEngine/SDKs/OvDebug/include
  -IEngine/SDKs/OvMaths/include -IEngine/SDKs/OvPhysics/include -IEngine/SDKs/OvRendering/include
  -IEngine/SDKs/OvTools/include -IEngine/SDKs/OvUI/include -IEngine/SDKs/OvWindowing/include
  -IApplications/OvEditor/include -IApplications/OvGame/include
  -IThirdParty/Sources/baregl/include -IThirdParty/Sources/baregl/src
  -IThirdParty/Sources/bullet3/bullet -IThirdParty/Sources/soloud/include -IThirdParty/Sources/ImGui/include
  -IThirdParty/Sources/glfw/include
  -IThirdParty/SDKs/Luau-0.746/Source/VM/include -IThirdParty/SDKs/Luau-0.746/Source/VM/src
  -IThirdParty/SDKs/Luau-0.746/Source/Compiler/include -IThirdParty/SDKs/Luau-0.746/Source/Ast/include
  -IThirdParty/SDKs/Luau-0.746/Source/Bytecode/include -IThirdParty/SDKs/Luau-0.746/Source/Common/include
  -IThirdParty/Sources/tinyxml2/include -IThirdParty/Sources/tracy -IThirdParty/Sources/freetype/include
  -IThirdParty/Sources/stb_image/include -IThirdParty/Sources/assimp
  -IThirdParty/Sources/assimp/include -IThirdParty/Sources/assimp/code -IThirdParty/Sources/assimp/contrib
  -IThirdParty/Sources/assimp/contrib/unzip -IThirdParty/Sources/assimp/contrib/zlib
  -IThirdParty/Sources/assimp/contrib/pugixml/src -IThirdParty/Sources/assimp/contrib/rapidjson/include
  -IThirdParty/Sources/assimp/contrib/utf8cpp/source
  -IThirdParty/SDKs/Vulkan-1.4.357.0/x86_64/include
)

fail=0
# Optional compatibility shim dir (e.g. a stub <format> for older GCC) may be
# provided through the SYNTAX_SHIM environment variable.
shim=()
if [ -n "${SYNTAX_SHIM:-}" ] && [ -d "$SYNTAX_SHIM" ]; then
  shim=(-isystem "$SYNTAX_SHIM")
fi
for f in "$@"; do
  if ! g++ -std=c++20 -fsyntax-only -w "${shim[@]}" "${INC[@]}" -DLUA_SCRIPT '-DOVERLOAD_VERSION="0.0.0"' "$f" 2> /tmp/syntax_err.txt; then
    echo "FAIL: $f"
    head -40 /tmp/syntax_err.txt
    fail=1
  else
    echo "OK:   $f"
  fi
done
exit $fail
