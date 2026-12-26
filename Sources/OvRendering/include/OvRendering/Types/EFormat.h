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
	* Base texture formats (channel layouts)
	*/
	enum class EFormat : uint8_t
	{
		RED,
		RG,
		RGB,
		BGR,
		RGBA,
		BGRA,
		DEPTH_COMPONENT,
		DEPTH_STENCIL
	};
}
