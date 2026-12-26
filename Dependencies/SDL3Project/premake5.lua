-- SDL3 (windowing / inputs) built from the Dependencies/SDL3 submodule.
-- SDL ships a CMake build; this project compiles the C sources directly with
-- premake so the whole workspace keeps building the same way, like PhysX.
--
-- Generated build configuration headers live next to this file:
--   linux/SDL_build_config.h    (derived from SDL's SDL_build_config.h.cmake)
--   windows/SDL_build_config.h  (derived from SDL's SDL_build_config_windows.h)
-- They are placed first on the include path so that <SDL3/SDL_build_config.h>
-- resolves to them instead of generating one with CMake.
--
-- Enabled drivers (see the config headers for the full list):
--   Video:   X11 (dlopen) + Windows, always Vulkan capable, dummy/offscreen
--   Audio:   dummy (+ WASAPI/disk on Windows) -- Overload mixes via SoLoud
--   Render:  software + Vulkan
-- Wayland/KMSDRM/HIDAPI are intentionally disabled to avoid extra development
-- headers (wayland-client, libdrm, hidapi) being required at build time.

project "SDL3"
	kind "StaticLib"
	language "C"
	cdialect "C17"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	warnings "Off"

	defines {
		"SDL_BUILDING_LIBRARY",
	}

	files {
		dependdir .. "SDL3/src/**.c",
		dependdir .. "SDL3/src/**.h",
	}

	-- Drivers that are never compiled by Overload (disabled in the config
	-- headers above, or for platforms we don't target). Everything else is
	-- kept and guarded by SDL's own driver macros.
	removefiles {
		-- Tests / tooling
		dependdir .. "SDL3/src/test/**",
		dependdir .. "SDL3/test/**",
		-- Platforms we don't target
		dependdir .. "SDL3/src/core/android/**",
		dependdir .. "SDL3/src/core/gdk/**",
		dependdir .. "SDL3/src/core/haiku/**",
		dependdir .. "SDL3/src/core/freebsd/**",
		dependdir .. "SDL3/src/core/openbsd/**",
		dependdir .. "SDL3/src/video/android/**",
		dependdir .. "SDL3/src/video/cocoa/**",
		dependdir .. "SDL3/src/video/emscripten/**",
		dependdir .. "SDL3/src/video/haiku/**",
		dependdir .. "SDL3/src/video/kmsdrm/**",
		dependdir .. "SDL3/src/video/n3ds/**",
		dependdir .. "SDL3/src/video/ps2/**",
		dependdir .. "SDL3/src/video/psp/**",
		dependdir .. "SDL3/src/video/qnx/**",
		dependdir .. "SDL3/src/video/riscos/**",
		dependdir .. "SDL3/src/video/vita/**",
		dependdir .. "SDL3/src/video/wayland/**",
		dependdir .. "SDL3/src/audio/aaudio/**",
		dependdir .. "SDL3/src/audio/alsa/**",
		dependdir .. "SDL3/src/audio/coreaudio/**",
		dependdir .. "SDL3/src/audio/directsound/**",
		dependdir .. "SDL3/src/audio/emscripten/**",
		dependdir .. "SDL3/src/audio/haiku/**",
		dependdir .. "SDL3/src/audio/jack/**",
		dependdir .. "SDL3/src/audio/n3ds/**",
		dependdir .. "SDL3/src/audio/netbsd/**",
		dependdir .. "SDL3/src/audio/openslES/**",
		dependdir .. "SDL3/src/audio/pipewire/**",
		dependdir .. "SDL3/src/audio/ps2/**",
		dependdir .. "SDL3/src/audio/psp/**",
		dependdir .. "SDL3/src/audio/pulseaudio/**",
		dependdir .. "SDL3/src/audio/qnx/**",
		dependdir .. "SDL3/src/audio/sndio/**",
		dependdir .. "SDL3/src/audio/vita/**",
		dependdir .. "SDL3/src/camera/android/**",
		dependdir .. "SDL3/src/camera/coremedia/**",
		dependdir .. "SDL3/src/camera/emscripten/**",
		dependdir .. "SDL3/src/camera/mediafoundation/**",
		dependdir .. "SDL3/src/camera/pipewire/**",
		dependdir .. "SDL3/src/camera/v4l2/**",
		dependdir .. "SDL3/src/camera/vita/**",
		dependdir .. "SDL3/src/dialog/android/**",
		dependdir .. "SDL3/src/dialog/cocoa/**",
		dependdir .. "SDL3/src/dialog/haiku/**",
		dependdir .. "SDL3/src/dialog/unix/**",
		dependdir .. "SDL3/src/filesystem/android/**",
		dependdir .. "SDL3/src/filesystem/cocoa/**",
		dependdir .. "SDL3/src/filesystem/emscripten/**",
		dependdir .. "SDL3/src/filesystem/gdk/**",
		dependdir .. "SDL3/src/filesystem/haiku/**",
		dependdir .. "SDL3/src/filesystem/n3ds/**",
		dependdir .. "SDL3/src/filesystem/ps2/**",
		dependdir .. "SDL3/src/filesystem/psp/**",
		dependdir .. "SDL3/src/filesystem/riscos/**",
		dependdir .. "SDL3/src/filesystem/vita/**",
		dependdir .. "SDL3/src/gpu/d3d12/**",
		dependdir .. "SDL3/src/gpu/metal/**",
		dependdir .. "SDL3/src/haptic/android/**",
		dependdir .. "SDL3/src/haptic/darwin/**",
		dependdir .. "SDL3/src/joystick/android/**",
		dependdir .. "SDL3/src/joystick/apple/**",
		dependdir .. "SDL3/src/joystick/bsd/**",
		dependdir .. "SDL3/src/joystick/darwin/**",
		dependdir .. "SDL3/src/joystick/emscripten/**",
		dependdir .. "SDL3/src/joystick/gdk/**",
		dependdir .. "SDL3/src/joystick/haiku/**",
		dependdir .. "SDL3/src/joystick/hidapi/**",
		dependdir .. "SDL3/src/joystick/n3ds/**",
		dependdir .. "SDL3/src/joystick/ps2/**",
		dependdir .. "SDL3/src/joystick/psp/**",
		dependdir .. "SDL3/src/joystick/vita/**",
		dependdir .. "SDL3/src/misc/android/**",
		dependdir .. "SDL3/src/misc/emscripten/**",
		dependdir .. "SDL3/src/misctrap/**",
		dependdir .. "SDL3/src/power/android/**",
		dependdir .. "SDL3/src/power/emscripten/**",
		dependdir .. "SDL3/src/power/haiku/**",
		dependdir .. "SDL3/src/power/n3ds/**",
		dependdir .. "SDL3/src/power/ps2/**",
		dependdir .. "SDL3/src/power/psp/**",
		dependdir .. "SDL3/src/power/vita/**",
		dependdir .. "SDL3/src/render/direct3d/**",
		dependdir .. "SDL3/src/render/direct3d11/**",
		dependdir .. "SDL3/src/render/direct3d12/**",
		dependdir .. "SDL3/src/render/gpu/**",
		dependdir .. "SDL3/src/render/metal/**",
		dependdir .. "SDL3/src/render/opengl/**",
		dependdir .. "SDL3/src/render/opengles2/**",
		dependdir .. "SDL3/src/render/ps2/**",
		dependdir .. "SDL3/src/render/psp/**",
		dependdir .. "SDL3/src/render/vitagxm/**",
		dependdir .. "SDL3/src/sensor/android/**",
		dependdir .. "SDL3/src/sensor/coremotion/**",
		dependdir .. "SDL3/src/sensor/n3ds/**",
		dependdir .. "SDL3/src/sensor/ps2/**",
		dependdir .. "SDL3/src/sensor/psp/**",
		dependdir .. "SDL3/src/sensor/vita/**",
		dependdir .. "SDL3/src/storage/steam/**",
		dependdir .. "SDL3/src/thread/generic/**",
		dependdir .. "SDL3/src/timer/android/**",
		dependdir .. "SDL3/src/timer/haiku/**",
		dependdir .. "SDL3/src/video/SDL_egl.c",
	}

	includedirs {
		-- Per-platform generated build config (must come first)
		filter { "system:windows" }
		"windows",
		filter { "system:linux" }
		"linux",
		filter {}
		dependdir .. "SDL3/include",
		dependdir .. "SDL3/src",
	}

	filter { "system:windows" }
		characterset "UTF8"
		links {
			"advapi32",
			"imm32",
			"ole32",
			"oleaut32",
			"setupapi",
			"shlwapi",
			"uuid",
			"version",
			"winmm",
		}
	filter {}

	filter { "system:linux" }
		defines { "_GNU_SOURCE", "_REENTRANT" }
		removefiles {
			-- Windows-only drivers (kept on Windows, they are empty TUs
			-- elsewhere thanks to SDL's driver guards, but their headers
			-- are not available on Linux).
			dependdir .. "SDL3/src/video/windows/**",
			dependdir .. "SDL3/src/audio/wasapi/**",
			dependdir .. "SDL3/src/joystick/windows/**",
			dependdir .. "SDL3/src/haptic/windows/**",
			dependdir .. "SDL3/src/power/windows/**",
			dependdir .. "SDL3/src/filesystem/windows/**",
			dependdir .. "SDL3/src/locale/windows/**",
			dependdir .. "SDL3/src/dialog/windows/**",
			dependdir .. "SDL3/src/thread/windows/**",
			dependdir .. "SDL3/src/timer/windows/**",
			dependdir .. "SDL3/src/core/windows/**",
			dependdir .. "SDL3/src/misc/windows/**",
			dependdir .. "SDL3/src/sensor/windows/**",
		}
		filter {}

	filter { "system:windows" }
		removefiles {
			-- POSIX-only drivers (empty TUs on Windows, excluded for hygiene)
			dependdir .. "SDL3/src/video/x11/**",
			dependdir .. "SDL3/src/joystick/linux/**",
			dependdir .. "SDL3/src/haptic/linux/**",
			dependdir .. "SDL3/src/power/linux/**",
			dependdir .. "SDL3/src/filesystem/posix/**",
			dependdir .. "SDL3/src/locale/posix/**",
			dependdir .. "SDL3/src/thread/posix/**",
			dependdir .. "SDL3/src/timer/posix/**",
			dependdir .. "SDL3/src/core/linux/**",
			dependdir .. "SDL3/src/core/unix/**",
		}
	filter {}

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
