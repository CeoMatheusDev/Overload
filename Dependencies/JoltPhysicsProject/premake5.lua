project "Jolt"
	kind "StaticLib"
	language "C++"
	cppdialect "C++17"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	warnings "Off"

	files {
		dependdir .. "JoltPhysics/Jolt/**.h",
		dependdir .. "JoltPhysics/Jolt/**.cpp"
	}

	removefiles {
		dependdir .. "JoltPhysics/Jolt/Compute/DX12/**",
		dependdir .. "JoltPhysics/Jolt/Compute/MTL/**",
		dependdir .. "JoltPhysics/Jolt/Compute/VK/**",
		dependdir .. "JoltPhysics/Jolt/Compute/WGPU/**"
	}

	includedirs { dependdir .. "JoltPhysics/" }
	defines { "JPH_OBJECT_LAYER_BITS=16" }

	filter { "system:linux" }
		buildoptions { "-pthread" }
		linkoptions { "-pthread" }
	filter {}

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG", "JPH_DEBUG_RENDERER", "JPH_PROFILE_ENABLED" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
