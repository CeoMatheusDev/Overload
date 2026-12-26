/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvRendering/Types/EFormat.h>
#include <OvRendering/Types/EInternalFormat.h>
#include <OvRendering/Types/EPixelDataType.h>
#include <OvRendering/Types/ETextureFilteringMode.h>
#include <OvRendering/Types/ETextureWrapMode.h>

#include <optional>

namespace OvRendering::Data
{
	/**
	* Structure that holds additional data for mutable (renderable) textures
	*/
	struct MutableTextureDesc
	{
		Types::EFormat format = Types::EFormat::RGBA;
		Types::EPixelDataType type = Types::EPixelDataType::UNSIGNED_BYTE;
		const void* data = nullptr;
	};

	/**
	* Structure that holds the description of a texture
	*/
	struct TextureDesc
	{
		uint32_t width = 0;
		uint32_t height = 0;
		Types::ETextureFilteringMode minFilter = Types::ETextureFilteringMode::LINEAR_MIPMAP_LINEAR;
		Types::ETextureFilteringMode magFilter = Types::ETextureFilteringMode::LINEAR;
		Types::ETextureWrapMode horizontalWrap = Types::ETextureWrapMode::REPEAT;
		Types::ETextureWrapMode verticalWrap = Types::ETextureWrapMode::REPEAT;
		Types::EInternalFormat internalFormat = Types::EInternalFormat::RGBA;
		bool useMipMaps = true;
		std::optional<MutableTextureDesc> mutableDesc = std::nullopt;
	};
}
