/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace OvRendering::Data
{
	/**
	* Struct representing a range of memory in a buffer.
	*/
	struct BufferMemoryRange
	{
		uint64_t offset;
		uint64_t size;
	};
}
