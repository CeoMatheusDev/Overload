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
	* Primitive topologies supported when drawing
	* @note Only a subset maps to core Vulkan topologies (POINTS, LINES,
	* LINE_STRIP, TRIANGLES, TRIANGLE_STRIP). Other values are kept for API
	* compatibility and fall back to TRIANGLES in the Vulkan driver.
	*/
	enum class EPrimitiveMode : uint8_t
	{
		POINTS,
		LINES,
		LINE_LOOP,
		LINE_STRIP,
		TRIANGLES,
		TRIANGLE_STRIP,
		TRIANGLE_FAN,
		LINES_ADJACENCY,
		LINE_STRIP_ADJACENCY,
		TRIANGLES_ADJACENCY,
		TRIANGLE_STRIP_ADJACENCY,
		PATCHES
	};
}
