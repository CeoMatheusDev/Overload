/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

namespace OvRendering::Settings
{
	/**
	* Available rendering backends
	*/
	enum class ERenderingBackend
	{
		OPENGL,
		VULKAN,
		AUTO
	};
}