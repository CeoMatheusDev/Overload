-- PhysX SDK (CPU only) built from the Dependencies/PhysX submodule.
-- The SDK is huge and ships its own CMake build system; this project compiles
-- the CPU sources directly so that the whole workspace keeps building with
-- premake, like every other dependency.

project "PhysX"
	kind "StaticLib"
	language "C++"
	cppdialect "C++14"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	warnings "Off"
	staticruntime "Off"

	defines {
		"PX_PHYSX_STATIC_LIB",
		"PX_PUBLIC_RELEASE=1",
		"DISABLE_CUDA_PHYSX",
		"PX_SUPPORT_PVD=0",
		"PX_SUPPORT_OMNI_PVD=0",
		"PX_NVTX=0",
	}

	files {
		dependdir .. "PhysX/physx/source/**.cpp",
	}

	removefiles {
		-- GPU / CUDA only
		dependdir .. "PhysX/physx/source/cudamanager/**",
		dependdir .. "PhysX/physx/source/gpuarticulation/**",
		dependdir .. "PhysX/physx/source/gpubroadphase/**",
		dependdir .. "PhysX/physx/source/gpucommon/**",
		dependdir .. "PhysX/physx/source/gpunarrowphase/**",
		dependdir .. "PhysX/physx/source/gpusimulationcontroller/**",
		dependdir .. "PhysX/physx/source/gpusolver/**",
		dependdir .. "PhysX/physx/source/physxgpu/**",
		-- Not used by the engine
		dependdir .. "PhysX/physx/source/physxvehicle/**",
		dependdir .. "PhysX/physx/source/compiler/**",
		-- GPU-only extensions
		dependdir .. "PhysX/physx/source/physxextensions/src/ExtDeformableSkinning.cpp",
		dependdir .. "PhysX/physx/source/physxextensions/src/ExtParticleExt.cpp",
	}

	includedirs {
		dependdir .. "PhysX/physx/include",
		dependdir .. "PhysX/physx/pvdruntime/include",
		dependdir .. "PhysX/physx/source/common/include",
		dependdir .. "PhysX/physx/source/common/src",
		dependdir .. "PhysX/physx/source/geomutils/include",
		dependdir .. "PhysX/physx/source/geomutils/src",
		dependdir .. "PhysX/physx/source/geomutils/src/ccd",
		dependdir .. "PhysX/physx/source/geomutils/src/common",
		dependdir .. "PhysX/physx/source/geomutils/src/contact",
		dependdir .. "PhysX/physx/source/geomutils/src/convex",
		dependdir .. "PhysX/physx/source/geomutils/src/distance",
		dependdir .. "PhysX/physx/source/geomutils/src/gjk",
		dependdir .. "PhysX/physx/source/geomutils/src/hf",
		dependdir .. "PhysX/physx/source/geomutils/src/intersection",
		dependdir .. "PhysX/physx/source/geomutils/src/mesh",
		dependdir .. "PhysX/physx/source/geomutils/src/pcm",
		dependdir .. "PhysX/physx/source/geomutils/src/sweep",
		dependdir .. "PhysX/physx/source/physxgpu/include",
		dependdir .. "PhysX/physx/source/immediatemode/include",
		dependdir .. "PhysX/physx/source/lowlevel/api/include",
		dependdir .. "PhysX/physx/source/lowlevel/common/include",
		dependdir .. "PhysX/physx/source/lowlevel/common/include/collision",
		dependdir .. "PhysX/physx/source/lowlevel/common/include/pipeline",
		dependdir .. "PhysX/physx/source/lowlevel/common/include/utils",
		dependdir .. "PhysX/physx/source/lowlevel/software/include",
		dependdir .. "PhysX/physx/source/lowlevelaabb/include",
		dependdir .. "PhysX/physx/source/lowlevelaabb/src",
		dependdir .. "PhysX/physx/source/lowleveldynamics/include",
		dependdir .. "PhysX/physx/source/lowleveldynamics/shared",
		dependdir .. "PhysX/physx/source/lowleveldynamics/src",
		dependdir .. "PhysX/physx/source/omnipvd",
		dependdir .. "PhysX/physx/source/physx/src",
		dependdir .. "PhysX/physx/source/physxextensions/src",
		dependdir .. "PhysX/physx/source/physxextensions/src/serialization/Binary",
		dependdir .. "PhysX/physx/source/physxextensions/src/serialization/File",
		dependdir .. "PhysX/physx/source/physxextensions/src/serialization/Xml",
		dependdir .. "PhysX/physx/source/physxmetadata/core/include",
		dependdir .. "PhysX/physx/source/physxmetadata/extensions/include",
		dependdir .. "PhysX/physx/source/pvd/include",
		dependdir .. "PhysX/physx/source/filebuf/include",
		dependdir .. "PhysX/physx/source/scenequery/include",
		dependdir .. "PhysX/physx/source/simulationcontroller/include",
		dependdir .. "PhysX/physx/source/simulationcontroller/src",
		dependdir .. "PhysX/physx/source/task/include",
	}

	-- Definitions that only apply to a couple of translation units.
	filter { "files:**/physxcooking/src/**" }
		defines { "PX_COOKING" }

	filter { "files:**/task/src/**" }
		defines { "_LIB" }

	filter "system:linux"
		removefiles {
			dependdir .. "PhysX/physx/source/**/windows/**",
		}
		includedirs {
			dependdir .. "PhysX/physx/include/foundation/linux",
		}
		defines {
			"_GLIBCXX_USE_CXX11_ABI=1",
			"PX_PHYSX_GPU_SHARED_LIB_NAME=libPhysXGpu_64.so",
		}
		buildoptions {
			"-fno-exceptions",
			"-fno-rtti",
			"-fPIC",
			"-ffunction-sections",
			"-fdata-sections",
			"-fvisibility=hidden",
			"-fno-strict-aliasing",
		}
		links {
			"dl",
			"pthread",
		}

	-- GCC only: PhysX's OmniPVD sampler needs relaxed template diagnostics.
	-- Clang (the workspace Linux toolset) compiles it without any extra flag.
	filter { "system:linux", "toolset:gcc", "files:**/omnipvd/OmniPvdPxSampler.cpp" }
		buildoptions { "-fpermissive", "-Wno-error" }

	filter "system:windows"
		removefiles {
			dependdir .. "PhysX/physx/source/**/unix/**",
			dependdir .. "PhysX/physx/source/**/linux/**",
		}
		includedirs {
			dependdir .. "PhysX/physx/include/foundation/windows",
			dependdir .. "PhysX/physx/source/common/include/windows",
			dependdir .. "PhysX/physx/source/common/src/windows",
			dependdir .. "PhysX/physx/source/lowlevel/software/include/windows",
			dependdir .. "PhysX/physx/source/lowlevel/common/include/pipeline/windows",
			dependdir .. "PhysX/physx/source/lowleveldynamics/include/windows",
			dependdir .. "PhysX/physx/source/lowlevelaabb/windows/include",
			dependdir .. "PhysX/physx/source/lowlevel/windows/include",
		}
		defines {
			"WIN32",
			"WIN64",
			"_CRT_SECURE_NO_DEPRECATE",
			"_CRT_NONSTDC_NO_DEPRECATE",
			"_WINSOCK_DEPRECATED_NO_WARNINGS",
			"PX_PHYSX_GPU_SHARED_LIB_NAME=PhysXGpu_64.dll",
		}
		buildoptions {
			"/EHs-c-",
			"/GR-",
		}

	filter { "configurations:Debug" }
		defines { "PX_DEBUG=1", "PX_CHECKED=1" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
