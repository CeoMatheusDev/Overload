#!/usr/bin/env bash
# Builds the PhysX SDK (CPU only, the same way Dependencies/PhysXProject does) and then builds
# and runs the headless OvPhysics test.
#
# Usage: Tests/Physics/run.sh [compiler]
#
# The PhysX submodule has to be checked out first:
#   git submodule update --init Dependencies/PhysX
#
# The PhysX objects are cached in Tests/Physics/build/physx, so only the first run is slow.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
CXX="${1:-g++}"

PHYSX_SRC="${PHYSX_SRC:-${ROOT}/Dependencies/PhysX}"
BUILD="${SCRIPT_DIR}/build"
PHYSX_BUILD="${BUILD}/physx"
PHYSX_LIB="${PHYSX_BUILD}/libPhysX.a"
TEST_OUT="${BUILD}/ovphysics_test"

if [ ! -d "${PHYSX_SRC}/physx/source" ]; then
	echo "[error] The PhysX submodule is not checked out." >&2
	echo "        Run: git submodule update --init Dependencies/PhysX" >&2
	exit 1
fi

# Builds a single PhysX translation unit (mirrors Dependencies/PhysXProject/premake5.lua)
cat > "${BUILD}/cc-physx.sh" <<EOF
#!/usr/bin/env bash
set -euo pipefail
file="\$1"
obj="\${PHYSX_BUILD}/obj/\$(echo "\${file#./}" | tr '/' '_').o"
[ -f "\${obj}" ] && exit 0
extra=()
case "\${file}" in
	./physxcooking/src/*) extra+=(-DPX_COOKING) ;;
	./task/src/*) extra+=(-D_LIB) ;;
	./omnipvd/OmniPvdPxSampler.cpp) extra+=(-fpermissive) ;;
esac
cd "\${PHYSX_SRC}/physx/source"
"\${CXX}" -std=c++14 -O2 -fno-exceptions -fno-rtti -fPIC -ffunction-sections -fdata-sections \\
	-fvisibility=hidden -fno-strict-aliasing -w -c \\
	-DPX_PHYSX_STATIC_LIB -DPX_PUBLIC_RELEASE=1 -DDISABLE_CUDA_PHYSX -DPX_SUPPORT_PVD=0 \\
	-DPX_SUPPORT_OMNI_PVD=0 -DPX_NVTX=0 -D_GLIBCXX_USE_CXX11_ABI=1 -DNDEBUG \\
	-DPX_PHYSX_GPU_SHARED_LIB_NAME=libPhysXGpu_64.so \\
	-I"\${PHYSX_SRC}/physx/include" -I"\${PHYSX_SRC}/physx/include/foundation/linux" \\
	-I"\${PHYSX_SRC}/physx/pvdruntime/include" -I"\${PHYSX_SRC}/physx/source/common/include" \\
	-I"\${PHYSX_SRC}/physx/source/common/src" -I"\${PHYSX_SRC}/physx/source/geomutils/include" \\
	-I"\${PHYSX_SRC}/physx/source/geomutils/src" -I"\${PHYSX_SRC}/physx/source/geomutils/src/ccd" \\
	-I"\${PHYSX_SRC}/physx/source/geomutils/src/common" -I"\${PHYSX_SRC}/physx/source/geomutils/src/contact" \\
	-I"\${PHYSX_SRC}/physx/source/geomutils/src/convex" -I"\${PHYSX_SRC}/physx/source/geomutils/src/distance" \\
	-I"\${PHYSX_SRC}/physx/source/geomutils/src/gjk" -I"\${PHYSX_SRC}/physx/source/geomutils/src/hf" \\
	-I"\${PHYSX_SRC}/physx/source/geomutils/src/intersection" -I"\${PHYSX_SRC}/physx/source/geomutils/src/mesh" \\
	-I"\${PHYSX_SRC}/physx/source/geomutils/src/pcm" -I"\${PHYSX_SRC}/physx/source/geomutils/src/sweep" \\
	-I"\${PHYSX_SRC}/physx/source/physxgpu/include" -I"\${PHYSX_SRC}/physx/source/immediatemode/include" \\
	-I"\${PHYSX_SRC}/physx/source/lowlevel/api/include" -I"\${PHYSX_SRC}/physx/source/lowlevel/common/include" \\
	-I"\${PHYSX_SRC}/physx/source/lowlevel/common/include/collision" \\
	-I"\${PHYSX_SRC}/physx/source/lowlevel/common/include/pipeline" \\
	-I"\${PHYSX_SRC}/physx/source/lowlevel/common/include/utils" \\
	-I"\${PHYSX_SRC}/physx/source/lowlevel/software/include" \\
	-I"\${PHYSX_SRC}/physx/source/lowlevelaabb/include" -I"\${PHYSX_SRC}/physx/source/lowlevelaabb/src" \\
	-I"\${PHYSX_SRC}/physx/source/lowleveldynamics/include" -I"\${PHYSX_SRC}/physx/source/lowleveldynamics/shared" \\
	-I"\${PHYSX_SRC}/physx/source/lowleveldynamics/src" -I"\${PHYSX_SRC}/physx/source/omnipvd" \\
	-I"\${PHYSX_SRC}/physx/source/physx/src" -I"\${PHYSX_SRC}/physx/source/physxextensions/src" \\
	-I"\${PHYSX_SRC}/physx/source/physxextensions/src/serialization/Binary" \\
	-I"\${PHYSX_SRC}/physx/source/physxextensions/src/serialization/File" \\
	-I"\${PHYSX_SRC}/physx/source/physxextensions/src/serialization/Xml" \\
	-I"\${PHYSX_SRC}/physx/source/physxmetadata/core/include" \\
	-I"\${PHYSX_SRC}/physx/source/physxmetadata/extensions/include" \\
	-I"\${PHYSX_SRC}/physx/source/pvd/include" -I"\${PHYSX_SRC}/physx/source/filebuf/include" \\
	-I"\${PHYSX_SRC}/physx/source/scenequery/include" \\
	-I"\${PHYSX_SRC}/physx/source/simulationcontroller/include" \\
	-I"\${PHYSX_SRC}/physx/source/simulationcontroller/src" \\
	-I"\${PHYSX_SRC}/physx/source/task/include" \\
	"\${file}" -o "\${obj}"
EOF
chmod +x "${BUILD}/cc-physx.sh"

if [ ! -f "${PHYSX_LIB}" ]; then
	mkdir -p "${PHYSX_BUILD}/obj"
	JOBS="$(nproc 2>/dev/null || echo 4)"
	echo "[info] Building PhysX (CPU only), this is only done once..."
	(cd "${PHYSX_SRC}/physx/source" && find . -name '*.cpp' \
		-not -path './cudamanager/*' \
		-not -path './gpuarticulation/*' \
		-not -path './gpubroadphase/*' \
		-not -path './gpucommon/*' \
		-not -path './gpunarrowphase/*' \
		-not -path './gpusimulationcontroller/*' \
		-not -path './gpusolver/*' \
		-not -path './physxgpu/*' \
		-not -path './physxvehicle/*' \
		-not -path './compiler/*' \
		-not -path '*/windows/*' \
		-not -name 'ExtDeformableSkinning.cpp' \
		-not -name 'ExtParticleExt.cpp' | sort) | \
		xargs -P "${JOBS}" -I{} bash -c 'CXX="$0" PHYSX_SRC="$1" PHYSX_BUILD="$2" "$3" {}' \
			"${CXX}" "${PHYSX_SRC}" "${PHYSX_BUILD}" "${BUILD}/cc-physx.sh"
	ar rcs "${PHYSX_LIB}" "${PHYSX_BUILD}"/obj/*.o
fi

# Build the engine parts required by the test
INCLUDES=(
	-I"${ROOT}/Sources/OvPhysics/include"
	-I"${ROOT}/Sources/OvMaths/include"
	-I"${ROOT}/Sources/OvTools/include"
	-I"${ROOT}/Sources/OvDebug/include"
	-I"${PHYSX_SRC}/physx/include"
	-I"${PHYSX_SRC}/physx/include/foundation/linux"
	-I"${PHYSX_SRC}/physx/source/common/include"
)

# Some standard libraries (libstdc++ 12) do not ship <format> yet
if ! echo '#include <format>' | "${CXX}" -std=c++20 -x c++ -fsyntax-only - >/dev/null 2>&1; then
	INCLUDES+=(-I"${ROOT}/Tests/CoreSystems/compat")
fi

SOURCES=(
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Core/PhysicsEngine.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Entities/PhysicalBox.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Entities/PhysicalCapsule.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Entities/PhysicalConvex.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Entities/PhysicalMesh.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Entities/CharacterController.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Entities/Joint.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Entities/PhysicalObject.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Entities/PhysicalSphere.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Settings/CollisionMatrix.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Tools/Conversion.cpp"
	"${ROOT}/Sources/OvPhysics/src/OvPhysics/Tools/Cooking.cpp"
	"${ROOT}/Sources/OvMaths/src/OvMaths/FMatrix3.cpp"
	"${ROOT}/Sources/OvMaths/src/OvMaths/FMatrix4.cpp"
	"${ROOT}/Sources/OvMaths/src/OvMaths/FQuaternion.cpp"
	"${ROOT}/Sources/OvMaths/src/OvMaths/FTransform.cpp"
	"${ROOT}/Sources/OvMaths/src/OvMaths/FVector2.cpp"
	"${ROOT}/Sources/OvMaths/src/OvMaths/FVector3.cpp"
	"${ROOT}/Sources/OvMaths/src/OvMaths/FVector4.cpp"
	"${ROOT}/Sources/OvMaths/src/OvMaths/Internal/TransformNotifier.cpp"
	"${ROOT}/Sources/OvDebug/src/OvDebug/Assertion.cpp"
	"${ROOT}/Sources/OvDebug/src/OvDebug/ConsoleHandler.cpp"
	"${ROOT}/Sources/OvDebug/src/OvDebug/FileHandler.cpp"
	"${ROOT}/Sources/OvDebug/src/OvDebug/HistoryHandler.cpp"
	"${ROOT}/Sources/OvDebug/src/OvDebug/Logger.cpp"
	"${ROOT}/Sources/OvTools/src/OvTools/Time/Date.cpp"
	"${ROOT}/Sources/OvTools/src/OvTools/Utils/String.cpp"
	"${ROOT}/Sources/OvTools/src/OvTools/Utils/SystemCalls.cpp"
	"${SCRIPT_DIR}/main.cpp"
)

OBJECTS=()
mkdir -p "${BUILD}/obj"
for source in "${SOURCES[@]}"; do
	object="${BUILD}/obj/$(basename "${source}").o"
	"${CXX}" -std=c++20 -O1 -g -DPX_PHYSX_STATIC_LIB -DOVERLOAD_VERSION='"0.0.0"' \
		"${INCLUDES[@]}" -c "${source}" -o "${object}"
	OBJECTS+=("${object}")
done

"${CXX}" -o "${TEST_OUT}" "${OBJECTS[@]}" "${PHYSX_LIB}" -lpthread -ldl
"${TEST_OUT}"
