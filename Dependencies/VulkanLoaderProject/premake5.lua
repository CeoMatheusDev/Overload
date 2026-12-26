-- Vulkan-Loader built from the Dependencies/Vulkan-Loader submodule.
-- The loader ships a CMake build; this project compiles its C sources
-- directly with premake so the workspace stays CMake-free, like PhysX.
-- Linked statically. VK_NO_PROTOTYPES is defined only inside this project
-- (the loader's own sources need it); consumers use the regular Vulkan
-- prototypes from Vulkan-Headers and resolve the entry points from this
-- static library.

project "VulkanLoader"
	kind "StaticLib"
	language "C"
	cdialect "C17"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	warnings "Off"

	defines {
		"VK_NO_PROTOTYPES",
		"UNKNOWN_FUNCTIONS_SUPPORTED",
		"LOADER_ENABLE_LINUX_SORT",
	}

	files {
		dependdir .. "Vulkan-Loader/loader/*.c",
		dependdir .. "Vulkan-Loader/loader/*.h",
	}

	removefiles {
		dependdir .. "Vulkan-Loader/loader/asm_offset.c",
		dependdir .. "Vulkan-Loader/loader/dlopen_fuchsia.c",
		dependdir .. "Vulkan-Loader/loader/dirent_on_windows.c",
	}

	includedirs {
		dependdir .. "Vulkan-Headers/include",
		dependdir .. "Vulkan-Loader/loader",
		dependdir .. "Vulkan-Loader/include",
	}

	filter { "system:windows" }
		defines {
			"VK_USE_PLATFORM_WIN32_KHR",
		}
		links { "advapi32" }
	filter {}

	filter { "system:linux" }
		defines {
			"_GNU_SOURCE",
			"VK_USE_PLATFORM_XLIB_KHR",
			"VK_USE_PLATFORM_XCB_KHR",
		}
	filter {}

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
