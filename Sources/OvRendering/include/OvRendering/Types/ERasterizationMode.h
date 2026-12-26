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
	* Rasterization (polygon) modes
	*/
	enum class ERasterizationMode : uint8_t
	{
		POINT,
		LINE,
		FILL
	};
}
