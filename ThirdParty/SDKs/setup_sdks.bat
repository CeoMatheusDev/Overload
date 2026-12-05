@echo off
REM Script to download required SDK binaries for Windows
REM Run from project root

setlocal
set SDK_DIR=ThirdParty/SDKs
set VULKAN_VERSION=1.4.357.0
set VULKAN_ARCH=windows

echo Fetching Luau and PhysX sources...
git submodule update --init --depth 1

echo Downloading Vulkan SDK %VULKAN_VERSION%...
powershell -Command "Invoke-WebRequest -Uri 'https://sdk.lunarg.com/sdk/download/%VULKAN_VERSION%/%VULKAN_ARCH%/vulkansdk-windows-x86_64-%VULKAN_VERSION%.zip' -OutFile '/tmp/vulkansdk.zip'"
powershell -Command "Expand-Archive -Path '/tmp/vulkansdk.zip' -DestinationPath '%SDK_DIR%'"
del /tmp/vulkansdk.zip

echo SDKs downloaded successfully!
dir %SDK_DIR%
