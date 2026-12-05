#!/bin/bash
# Script to download required SDK binaries
# Run from project root

set -e

SDK_DIR="ThirdParty/SDKs"
VULKAN_VERSION="1.4.357.0"
VULKAN_ARCH="linux"

echo "Fetching Luau and PhysX sources..."
git submodule update --init --depth 1

echo "Downloading Vulkan SDK $VULKAN_VERSION..."
wget -q "https://sdk.lunarg.com/sdk/download/$VULKAN_VERSION/$VULKAN_ARCH/vulkansdk-linux-x86_64-$VULKAN_VERSION.tar.gz" -O /tmp/vulkansdk.tar.gz
tar xzf /tmp/vulkansdk.tar.gz -C "$SDK_DIR/" --strip-components=0
mv "$SDK_DIR/vulkansdk-$VULKAN_VERSION.$VULKAN_ARCH" "$SDK_DIR/Vulkan-1.4.357.0" 2>/dev/null || true
rm /tmp/vulkansdk.tar.gz

echo "SDKs downloaded successfully!"
echo ""
echo "Directory structure:"
ls -la "$SDK_DIR/"
