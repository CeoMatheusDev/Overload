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

subdir('build-aux')

# PhysX SDK paths (using relative paths for source, absolute for libs)
physx_include = include_directories('SDK/PhysX-5.13.0/Source/physx/include')
physx_lib_dir = '/home/matheus/Documentos/Nova pasta (2)/SDK/PhysX-5.13.0/Source/physx/lib/bin/linux.x86_64/release'
physx_libs = [
  cpp.find_library('PhysX_static_64', dirs: physx_lib_dir),
  cpp.find_library('PhysXCommon_static_64', dirs: physx_lib_dir),
  cpp.find_library('PhysXFoundation_static_64', dirs: physx_lib_dir),
  cpp.find_library('PhysXExtensions_static_64', dirs: physx_lib_dir),
  cpp.find_library('PhysXPvdSDK_static_64', dirs: physx_lib_dir),
]

# Vulkan SDK paths
vulkan_include = include_directories('SDK/Vulkan-1.4.357.0/x86_64/include')
vulkan_lib_dir = '/home/matheus/Documentos/Nova pasta (2)/SDK/Vulkan-1.4.357.0/x86_64/lib/VulkanLoader/lib'
vulkan_libs = [cpp.find_library('vulkan', dirs: vulkan_lib_dir)]

inc = include_directories('Sources/OvAudio/include', 'Sources/OvCore/include', 'Sources/OvDebug/include',
  'Sources/OvMaths/include', 'Sources/OvPhysics/include', 'Sources/OvRendering/include',
  'Sources/OvTools/include', 'Sources/OvUI/include', 'Sources/OvWindowing/include',
  'Sources/OvEditor/include', 'Sources/OvGame/include', 'Dependencies/baregl/include', 'Dependencies/baregl/src',
  'Dependencies/bullet3/bullet', 'Dependencies/soloud/include', 'Dependencies/ImGui/include',
  'Dependencies/glfw/include',
  'SDK/Luau-0.746/Source/VM/include', 'SDK/Luau-0.746/Source/VM/src',
  'SDK/Luau-0.746/Source/Compiler/include', 'SDK/Luau-0.746/Source/Ast/include',
  'SDK/Luau-0.746/Source/Bytecode/include', 'SDK/Luau-0.746/Source/Common/include',
  'SDK/PhysX-5.13.0/Source/physx/include',
  'SDK/Vulkan-1.4.357.0/x86_64/include',
  'Dependencies/tinyxml2/include', 'Dependencies/tracy', 'Dependencies/freetype/include',
  'Dependencies/freetype/src', 'Dependencies/stb_image/include', 'Dependencies/assimp',
  'Dependencies/assimp/include', 'Dependencies/assimp/code', 'Dependencies/assimp/contrib',
  'Dependencies/assimp/contrib/unzip',
  'Dependencies/assimp/contrib/zlib', 'Dependencies/assimp/contrib/pugixml/src',
  'Dependencies/assimp/contrib/rapidjson/include', 'Dependencies/assimp/contrib/utf8cpp/source')

platform_deps = [dependency('threads')]
# PhysX libraries
platform_deps += physx_libs
# Vulkan library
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
    sdk_inc += include_directories('Dependencies/bullet3')
    sdk_inc += physx_include
    extra_cpp_args += ['-DOVPHYSICS_BULLET', '-DOVPHYSICS_PHYSX']
  endif
  sdk_libs += static_library(name, sources, include_directories: sdk_inc, cpp_args: extra_cpp_args)
endforeach
editor_sources = OvEditor_sources
game_sources = OvGame_sources
if windows
  rc = import('windows')
  editor_sources += rc.compile_resources('Sources/OvEditor/OvEditor.rc', include_directories: include_directories('Sources/OvEditor'))
  game_sources += rc.compile_resources('Sources/OvGame/OvGame.rc', include_directories: include_directories('Sources/OvGame'))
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
install_subdir('Resources/Engine', install_dir: 'Data')
install_subdir('Resources/Editor', install_dir: 'Data')
install_data('Sources/OvEditor/layout.ini', install_dir: 'Config', rename: 'layout.default.ini')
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
