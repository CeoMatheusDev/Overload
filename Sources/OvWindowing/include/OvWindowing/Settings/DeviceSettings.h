/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace OvWindowing::Settings
{
	/**
	* Contains device settings
	* @note The OpenGL context hints (version, profile, MSAA samples) that
	* existed before the SDL3/Vulkan migration were removed: windows are now
	* created without a GL context (SDL_WINDOW_VULKAN) and present through
	* the Vulkan swapchain owned by OvRendering::Context::Driver.
	*/
	struct DeviceSettings
	{
		/**
		* Enables Vulkan validation layers and a debug-utils messenger
		* (when the validation layer is available on the system).
		*/
		bool debugProfile = false;

		/**
		* @deprecated MSAA sample count of the (removed) OpenGL context.
		* Kept for compatibility with existing project settings files: it is
		* currently ignored, multisampling is driven by the rendering
		* pipeline state (see OvRendering::Data::PipelineState::multisample).
		*/
		uint8_t samples = 4;
	};
}
