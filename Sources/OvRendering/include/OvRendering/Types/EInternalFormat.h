/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace OvRendering::Types
{
	/**
	* Internal texture formats (subset covering the formats used by the engine)
	*/
	enum class EInternalFormat : uint8_t
	{
		UNKNOWN,
		DEPTH_COMPONENT,
		DEPTH_COMPONENT32F,
		DEPTH_STENCIL,
		DEPTH24_STENCIL8,
		RED,
		R8,
		RG,
		RG8,
		RGB,
		RGB8,
		RGBA,
		RGBA8,
		SRGB8_ALPHA8,
		R16F,
		RG16F,
		RGB16F,
		RGBA16F,
		R32F,
		RG32F,
		RGB32F,
		RGBA32F
	};
}
