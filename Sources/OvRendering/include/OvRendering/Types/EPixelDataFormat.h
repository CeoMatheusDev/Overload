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
	* Pixel data formats used for texture uploads and readbacks
	*/
	enum class EPixelDataFormat : uint8_t
	{
		RED,
		RG,
		RGB,
		BGR,
		RGBA,
		BGRA,
		DEPTH_COMPONENT,
		STENCIL_INDEX
	};
}
