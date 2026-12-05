project('Overload', ['c', 'cpp'],
  meson_version: '>=1.12.1', default_options: ['c_std=c17', 'cpp_std=c++20', 'warning_level=1', 'default_library=static', 'b_ndebug=if-release'])

cpp = meson.get_compiler('cpp')
cc = meson.get_compiler('c')
windows = host_machine.system() == 'windows'
if not windows and host_machine.system() != 'linux'
  error('Only Linux and Windows are supported')
endif
if get_option('publish') and get_option('buildtype') != 'release'
  error('Publish requires --buildtype=release')
endif
version_define = '-DOVERLOAD_VERSION="' + import('fs').read('VERSION.txt').strip() + '"'
common_args = ['-DLUA_SCRIPTING', version_define]
if get_option('buildtype') == 'debug'
  common_args += ['-DDEBUG', '-D_DEBUG']
endif
if not get_option('publish')
  common_args += ['-DTRACY_ENABLE', '-DTRACY_ON_DEMAND', '-DTRACY_MEMORY_ENABLE']
endif
add_project_arguments(common_args, language: ['c', 'cpp'])
if cpp.get_id() == 'msvc'
  add_project_arguments('/bigobj', '/FS', language: 'cpp')
endif

subdir('BuildSystem/Meson/build-aux')

# Include directories
inc = include_directories('Engine/SDKs/OvAudio/include', 'Engine/SDKs/OvCore/include', 'Engine/SDKs/OvDebug/include',
  'Engine/SDKs/OvMaths/include', 'Engine/SDKs/OvPhysics/include', 'Engine/SDKs/OvRendering/include',
  'Engine/SDKs/OvTools/include', 'Engine/SDKs/OvUI/include', 'Engine/SDKs/OvWindowing/include',
  'Applications/OvEditor/include', 'Applications/OvGame/include', 'ThirdParty/Sources/baregl/include', 'ThirdParty/Sources/baregl/src',
  'ThirdParty/Sources/bullet3/bullet', 'ThirdParty/Sources/soloud/include', 'ThirdParty/Sources/ImGui/include',
  'ThirdParty/Sources/glfw/include',
  'ThirdParty/SDKs/Luau-0.746/Source/VM/include', 'ThirdParty/SDKs/Luau-0.746/Source/VM/src',
  'ThirdParty/SDKs/Luau-0.746/Source/Compiler/include', 'ThirdParty/SDKs/Luau-0.746/Source/Ast/include',
  'ThirdParty/SDKs/Luau-0.746/Source/Bytecode/include', 'ThirdParty/SDKs/Luau-0.746/Source/Common/include',
  'ThirdParty/SDKs/PhysX-5.13.0/Source/physx/include',
  'ThirdParty/SDKs/Vulkan-1.4.357.0/x86_64/include',
  'ThirdParty/Sources/tinyxml2/include', 'ThirdParty/Sources/tracy', 'ThirdParty/Sources/freetype/include',
  'ThirdParty/Sources/freetype/src', 'ThirdParty/Sources/stb_image/include', 'ThirdParty/Sources/assimp',
  'ThirdParty/Sources/assimp/include', 'ThirdParty/Sources/assimp/code', 'ThirdParty/Sources/assimp/contrib',
  'ThirdParty/Sources/assimp/contrib/unzip',
  'ThirdParty/Sources/assimp/contrib/zlib', 'ThirdParty/Sources/assimp/contrib/pugixml/src',
  'ThirdParty/Sources/assimp/contrib/rapidjson/include', 'ThirdParty/Sources/assimp/contrib/utf8cpp/source')

# PhysX SDK paths (using relative paths for source, absolute for libs)
physx_include = include_directories('ThirdParty/SDKs/PhysX-5.13.0/Source/physx/include')
vulkan_include = include_directories('ThirdParty/SDKs/Vulkan-1.4.357.0/x86_64/include')

# Validate SDK library paths
if get_option('physx-lib-dir').strip() == ''
  physx_lib_dir = meson.project_source_root() / 'ThirdParty/SDKs/PhysX-5.13.0/Source/physx/lib/bin/linux.x86_64/release'
else
  physx_lib_dir = get_option('physx-lib-dir')
endif
if get_option('vulkan-lib-dir').strip() == ''
  vulkan_lib_dir = meson.project_source_root() / 'ThirdParty/SDKs/Vulkan-1.4.357.0/x86_64/lib/VulkanLoader/lib'
else
  vulkan_lib_dir = get_option('vulkan-lib-dir')
endif

platform_deps = [dependency('threads')]
# PhysX libraries
physx_libs = [
  # Static libraries: dependents must come before their dependencies.
  cpp.find_library('PhysXExtensions_static_64', dirs: physx_lib_dir),
  cpp.find_library('PhysX_static_64', dirs: physx_lib_dir),
  cpp.find_library('PhysXPvdSDK_static_64', dirs: physx_lib_dir),
  cpp.find_library('PhysXCommon_static_64', dirs: physx_lib_dir),
  cpp.find_library('PhysXFoundation_static_64', dirs: physx_lib_dir),
]
platform_deps += physx_libs
# Vulkan library
vulkan_libs = [cpp.find_library(windows ? 'vulkan-1' : 'vulkan', dirs: vulkan_lib_dir)]
platform_deps += vulkan_libs
platform_args = []
if windows
  foreach lib : ['opengl32', 'gdi32', 'user32', 'shell32', 'ole32', 'winmm', 'dbghelp', 'ws2_32']
    platform_deps += cpp.find_library(lib)
  endforeach
  if cpp.get_id() == 'msvc'
    platform_args += '/FORCE:MULTIPLE'
  endif
  glfw_files = glfw_common_sources + glfw_windows_sources
  glfw_defines = ['-D_GLFW_WIN32']
else
  foreach pkg : ['gl', 'x11', 'xcursor', 'xrandr', 'xinerama', 'xi']
    platform_deps += dependency(pkg)
  endforeach
  platform_deps += [cc.find_library('dl'), cc.find_library('m')]
  glfw_files = glfw_common_sources + glfw_linux_sources
  glfw_defines = ['-D_GLFW_X11', '-D_GNU_SOURCE']
  platform_args += '-Wl,--allow-multiple-definition'
endif

vendor_libs = []
vendor_libs += static_library('baregl', baregl_sources, include_directories: inc)
vendor_libs += static_library('bullet3', bullet3_sources, include_directories: inc, c_args: ['-DB3_USE_CLEW', '-DBT_USE_SSE_IN_API'], cpp_args: ['-DB3_USE_CLEW', '-DBT_USE_SSE_IN_API'])
vendor_libs += static_library('freetype', freetype_sources, include_directories: inc, c_args: '-DFT2_BUILD_LIBRARY')
vendor_libs += static_library('glfw', glfw_files, include_directories: inc, c_args: glfw_defines, dependencies: platform_deps)
vendor_libs += static_library('imgui', imgui_sources, include_directories: inc, cpp_args: '-DIMGUI_ENABLE_FREETYPE')
vendor_libs += static_library('luau', luau_sources, include_directories: inc)
vendor_libs += static_library('soloud', soloud_sources, include_directories: inc, c_args: ['-DWITH_MINIAUDIO', '-DWITH_NULL'], cpp_args: ['-DWITH_MINIAUDIO', '-DWITH_NULL'])
vendor_libs += static_library('tinyxml2', tinyxml2_sources, include_directories: inc)
vendor_libs += static_library('tracy', tracy_sources, include_directories: inc)
assimp_args = assimp_defines + ['-DRAPIDJSON_HAS_STDSTRING=1']
if not windows
  assimp_args += '-DHAVE_UNISTD_H'
endif
vendor_libs += static_library('assimp', assimp_sources, include_directories: inc, c_args: assimp_args, cpp_args: assimp_args)

sdk_libs = []
foreach name : ['OvAudio', 'OvCore', 'OvDebug', 'OvMaths', 'OvPhysics', 'OvRendering', 'OvTools', 'OvUI', 'OvWindowing']
  sources = get_variable(name + '_sources')
  sdk_inc = [inc]
  extra_cpp_args = []
  if name == 'OvPhysics'
    sdk_inc += include_directories('ThirdParty/Sources/bullet3')
    sdk_inc += physx_include
    extra_cpp_args += ['-DOVPHYSICS_BULLET', '-DOVPHYSICS_PHYSX', '-DPX_PHYSX_STATIC_LIB']
    # PhysX headers require exactly one of _DEBUG or NDEBUG.
    if get_option('buildtype') != 'debug'
      extra_cpp_args += '-DNDEBUG'
    endif
  endif
  sdk_libs += static_library(name, sources, include_directories: sdk_inc, cpp_args: extra_cpp_args)
endforeach
editor_sources = OvEditor_sources
game_sources = OvGame_sources
if windows
  rc = import('windows')
  editor_sources += rc.compile_resources('Applications/OvEditor/OvEditor.rc', include_directories: include_directories('Applications/OvEditor'))
  game_sources += rc.compile_resources('Applications/OvGame/OvGame.rc', include_directories: include_directories('Applications/OvGame'))
endif
exe_options = {'include_directories': inc, 'link_whole': sdk_libs + vendor_libs,
  'dependencies': platform_deps, 'link_args': platform_args,
  'win_subsystem': windows and get_option('buildtype') != 'debug' ? 'windows' : 'console'}
stage_config = 'Release'
if get_option('publish')
  stage_config = 'Publish'
elif get_option('buildtype') == 'debug'
  stage_config = 'Debug'
endif
game = executable('OvGame', game_sources, install: true, install_dir: 'Builder' / stage_config, kwargs: exe_options)
editor = executable('OvEditor', editor_sources, install: true, install_dir: '.', kwargs: exe_options)

# A separate prefix per build configuration creates a portable editor directory.
install_subdir('Engine/Resources/Engine', install_dir: 'Data')
install_subdir('Engine/Resources/Editor', install_dir: 'Data')
install_data('Applications/OvEditor/layout.ini', install_dir: 'Config', rename: 'layout.default.ini')
if windows
  install_data('Tools/tracy-profiler.exe', install_dir: 'Tools')
endif

if get_option('integration_tests')
  if get_option('buildtype') != 'debug'
    error('Integration tests require a Debug build so assertions remain enabled')
  endif
  scene_test = executable('scene-integration-test', 'Tests/Regression/SceneIntegration.cpp', kwargs: exe_options)
  test('scene-lua-physics', scene_test, timeout: 120)
endif

if get_option('graphics_tests')
  if get_option('buildtype') != 'debug'
    error('Graphics tests require a Debug build so assertions remain enabled')
  endif
  graphics_test = executable('graphics-integration-test', 'Tests/Regression/GraphicsIntegration.cpp', kwargs: exe_options)
  test('graphics-render', graphics_test, args: meson.project_source_root(), suite: 'graphics', timeout: 120)
endif
