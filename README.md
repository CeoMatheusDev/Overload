![overload-banner-2](https://github.com/user-attachments/assets/feef5188-582c-4812-bb80-b893026811ee)

<p align="center">
  <a href="https://github.com/Overload-Technologies/Overload/releases">Releases</a> |
  <a href="#screenshots">Screenshots</a> |
  <a href="#features">Features</a> |
  <a href="https://github.com/Overload-Technologies/Overload/wiki">Wiki</a> |
  <a href="https://github.com/Overload-Technologies/Overload/blob/develop/CONTRIBUTING.md">Contributing</a>
<br/>
<br/>
<br/>
<a href="https://github.com/Overload-Technologies/Overload/releases"><img alt="platforms" src="https://img.shields.io/badge/platforms-Windows-blue?style=flat-square"/></a>
<a href="https://github.com/Overload-Technologies/Overload/releases"><img alt="release" src="https://img.shields.io/github/v/release/adriengivry/overload?style=flat-square"/></a>
<a href="https://github.com/Overload-Technologies/Overload/tree/develop/Sources/Overload"><img alt="size" src="https://img.shields.io/github/repo-size/adriengivry/overload?style=flat-square"/></a>
<br/>
<a href="https://github.com/Overload-Technologies/Overload/issues"><img alt="issues" src="https://img.shields.io/github/issues-raw/adriengivry/overload.svg?color=yellow&style=flat-square"/></a>
<a href="https://github.com/Overload-Technologies/Overload/pulls"><img alt="pulls" src="https://img.shields.io/github/issues-pr-raw/adriengivry/overload?color=yellow&style=flat-square"/></a>
<br/>
<a href="https://github.com/Overload-Technologies/Overload/blob/develop/LICENSE"><img alt="license" src="https://img.shields.io/github/license/adriengivry/overload?color=green&style=flat-square"/></a>
<a href="https://github.com/Overload-Technologies/Overload/releases"><img alt="downloads" src="https://img.shields.io/github/downloads/adriengivry/overload/total?color=green&style=flat-square"></a>
<br/>
<br/>
<br/>
<a href="https://discord.gg/wqe775s"><img src="https://img.shields.io/discord/622075717659656195.svg?label=&logo=discord&logoColor=ffffff&color=7389D8&labelColor=6A7EC2" height=30></img></a>
</p>

> [!IMPORTANT]
> **Overload is not currently accepting external contributions.** Until further notice, issues and pull requests are disabled for external users.
>
> Looking for community-driven development? Try one of [these active forks](https://github.com/Overload-Technologies/Overload/forks?include=active&page=1&period=2y&sort_by=stargazer_counts).
> 
> ⚠️ **WARNING:** Overload Technologies does not vet, monitor, or endorse these forks, and is not responsible for any damage they may cause. Use them at your own risk.

# What's Overload?
Overload is a free, open-source 3D game engine made in C++ with Lua as its scripting language.

Originally created in 2019 by [Benjamin VIRANIN](https://github.com/BenjaminViranin), [Max BRUN](https://github.com/maxbrundev), and [Adrien GIVRY](https://github.com/adriengivry) as a graduation project, it has since evolved into an community-driven initiative supported by dozens of contributors.

Overload pillars are:
- 🐣 **Ease of use** – Inspired by other commercial engines, so you feel right at home.
- 🧊 **Simplicity** – Minimalistic by design, avoiding unnecessary complexity.
- 💭 **Pragmatic Design** – Features are carefully considered and deeply integrated.
- 📄 **Documentation** – Scripting API and documented source-code.
- 🤝 **Community-Driven** – Welcoming contributions and feedback from all developers.
- ⚙️ **Modern C++20** – Leveraging the power and safety of up-to-date C++ features.

# Features
- Lua scripting
- Game editor
- Prefab system
- Physically-Based Rendering (PBR)
- Custom shaders support
- Windows game building
- Profiling tools
- Material editor
- Spatial audio
- Rigidbody physics
- Skeletal animation
- And many more to come...

Check out our [issues](https://github.com/Overload-Technologies/Overload/issues) and [pull requests](https://github.com/Overload-Technologies/Overload/pulls) to learn more about what's coming next!

# Documentation
Check-out Overload's [documentation](https://github.com/Overload-Technologies/Overload/wiki) to find **sample projects**, **tutorials** & the **scripting API**!

# Getting Started

Before running Overload, we highly recommend [downloading one of Overload's sample projects](https://github.com/Overload-Technologies/Overload/wiki/Sample-Projects)!

## Pre-Built Binaries
In a rush? [Get the latest release](https://github.com/Overload-Technologies/Overload/releases)!

## Building From Sources

Overload uses Meson 1.12.1 and Ninja 1.13.2 (or newer), Python 3 and a C++20 compiler with `<format>` support. Install the build tools with `python -m pip install meson==1.12.1 ninja==1.13.2`. Luau and PhysX are Git submodules (`git submodule update --init --depth 1`); the other library sources are vendored. PhysX must be built as CPU static libraries before building the engine (see `physx/generate_projects.sh` in the PhysX submodule); pass `-Dphysx-lib-dir=<dir>` if they are not in `physx/lib/bin/linux.x86_64/release`.

### Linux

Install Clang with a C++20 standard library, pkg-config, OpenGL and X11 development packages (on Ubuntu: `libgl1-mesa-dev libx11-dev libxcursor-dev libxrandr-dev libxinerama-dev libxi-dev`). The editor also needs `zenity`. For example:

```sh
CC=clang CXX=clang++ ./Scripts/Linux/Build.sh Debug
./Scripts/Linux/Build.sh Release
./Scripts/Linux/Build.sh Publish
cd Build/Debug && ./OvEditor
```

### Windows

Run from an x64 Visual Studio developer command prompt with MSVC and the Windows SDK available:

```bat
Scripts\Windows\Build.bat Debug
Scripts\Windows\Build.bat Release
Scripts\Windows\Build.bat Publish
cd Build\Debug
OvEditor.exe
```

Build each configuration to make its game-export runtime available in `Build/<configuration>/Builder/{Debug,Release,Publish}`. The build scripts update previously built editors when another runtime is built. Run the editor from its staged directory. `Scripts/Linux/MakeReleaseBuild.sh --no-open` or `Scripts\Windows\MakeReleaseBuild.bat --no-open` builds all three configurations and packages Publish in `Releases/`.

Meson build directories are `Build/meson-debug`, `Build/meson-release`, and `Build/meson-publish`. Publish is a release build with `-Dpublish=true`, disabling Tracy instrumentation; Release retains it. The scripts configure Ninja, compile, invoke Meson install, and synchronize the available game runtimes. The project has no custom Python build scripts; Meson itself requires Python. If invoking Meson directly, configure with `--prefix` pointing to the desired staging directory, run `meson compile` and `meson install`, copy `Config/layout.default.ini` to `Config/layout-v2.ini` if needed, and supply the other game runtimes under `Builder/`. `gen_proj.sh` / `gen_proj.bat` configure Debug by default, or accept a configuration name. Update the explicit source lists in `build-aux/meson.build` when adding or removing translation units. Editor panel IDs are now stable; existing `layout.ini` files are left intact but are not migrated, and the editor starts with a new `layout-v2.ini` layout.

# Architecture
Overload is divided into 11 modules: 9 libraries (SDK), and 2 executables (Applications).

## Overload SDK
The Overload SDK is the core of the engine. It is a set of libraries used by our applications: `OvGame` and `OvEditor`.
We designed theses libraries with reusability in mind. They are highly modular and easy to extract from a game engine context.
- `OvDebug`: Logging and assertions.
- `OvTools`: Serialization, file system, platform, events, clock, and more.
- `OvMaths`: Vectors, matrices, quaternions, transforms.
- `OvAudio`: Audio engine, built around [SoLoud](https://github.com/jarikomppa/soloud).
- `OvPhysics`: Physics engine, built around [Bullet3](https://github.com/bulletphysics/bullet3).
- `OvRendering`: Rendering engine, built around [BareGL](https://github.com/adriengivry/baregl).
- `OvWindowing`: Handles inputs and windows using [GLFW](https://github.com/glfw/glfw).
- `OvUI`: Widget-based UI, leveraging [ImGui](https://github.com/ocornut/imgui) under the hood.
- `OvCore`: Component-based scene system, scripting, and resource management.

## Overload Applications
Overload applications use the Overload SDK to operate.
- `OvGame`: A data-driven executable for any game built with Overload.
- `OvEditor`: An editor for building your game.

![editor](https://github.com/user-attachments/assets/3e16c52f-1607-4c7b-a34b-c98348acdf70)

## Dependencies
Overload depends on a few third-party libraries:
- [BareGL](https://github.com/adriengivry/baregl) (C++20 OpengGL 4.5 wrapper)
- [GLFW](https://github.com/glfw/glfw) (Windowing and inputs)
- [Assimp](https://github.com/assimp/assimp) (3D model loader)
- [Bullet3](https://github.com/bulletphysics/bullet3) (Physics - fallback)
- [PhysX 5.13](https://github.com/NVIDIA-Omniverse/PhysX) (Physics - primary backend)
- [Vulkan 1.4](https://www.vulkan.org/) (Rendering - experimental, device initialization only; OpenGL does the rendering)
- [Luau 0.746](https://github.com/Roblox/luau) (Scripting)
- [SoLoud](https://github.com/jarikomppa/soloud) (Audio)
- [Tinyxml2](https://github.com/leethomason/tinyxml2) (XML serializer)
- [ImGui](https://github.com/ocornut/imgui) (GUI)
- [Meson](https://mesonbuild.com/) and [Ninja](https://ninja-build.org/) (Build system)

# Contributing
Overload is open to contributions of all kinds. Feel free to open issues (feature requests or bug reports) or submit pull requests.

If you'd like to contribute, please refer to our [contribution guildelines](https://github.com/Overload-Technologies/Overload/blob/develop/CONTRIBUTING.md).

# Minimum Requirements
| | |
|-|-|
| **RAM** | 1GB |
| **OS**  | Windows 7 & Linux |
| **GPU** | Graphics card supporting OpenGL 4.5 |
| **CPU** | x86_64 |

# Screenshots
![editor](https://github.com/user-attachments/assets/b1ab6300-774a-4733-a810-4cece269aef2)
![shading](https://github.com/user-attachments/assets/414c72e0-cea5-4710-8d5e-c8d03f56c00f)
![reflections](https://github.com/user-attachments/assets/2a54a9c4-1884-4271-ac77-1da57aa43a9b)
![pbr](https://github.com/user-attachments/assets/712d9b6e-4bf7-4cf7-ad23-01aeb1de9713)
![custom-shaders](https://github.com/user-attachments/assets/8cfed591-a565-45d2-aa4c-8e3926bdeea6)
![intel-sponza](https://github.com/user-attachments/assets/325fb0b5-54fc-4110-9011-5a51edcebf72)
![intel-sponza-2](https://github.com/user-attachments/assets/87acd196-09aa-4399-af71-f7ac6d1ee34f)
![intel-sponza-3](https://github.com/user-attachments/assets/28a8c112-d723-4e02-b790-a0b023dbc5c6)

## Lua security

Lua project scripts have access to the standard libraries, including filesystem, operating system, debugging, and module-loading functions. They are not sandboxed; only open and run projects and scripts you trust. `require` searches the project Assets directory before the default Lua module paths.
