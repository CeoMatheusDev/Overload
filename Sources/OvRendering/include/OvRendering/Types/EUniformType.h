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
	* Uniform types (material properties, as reflected from shader sources)
	*/
	enum class EUniformType : uint8_t
	{
		BOOL,
		INT,
		UNSIGNED_INT,
		FLOAT,
		FLOAT_VEC2,
		FLOAT_VEC3,
		FLOAT_VEC4,
		FLOAT_MAT3,
		FLOAT_MAT4,
		SAMPLER_2D,
		SAMPLER_CUBE
	};
}
