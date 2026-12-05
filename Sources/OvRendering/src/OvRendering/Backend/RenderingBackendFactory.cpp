/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvDebug/Logger.h>
#include <OvRendering/Backend/RenderingBackendFactory.h>
#include <OvRendering/Backend/OpenGLBackend.h>
#include <OvRendering/Backend/VulkanBackend.h>

namespace OvRendering::Backend
{
	std::unique_ptr<IRenderingBackend> CreateBackend(Settings::ERenderingBackend p_backendType)
	{
		switch (p_backendType)
		{
		case Settings::ERenderingBackend::OPENGL:
			return std::make_unique<OpenGLBackend>();
		case Settings::ERenderingBackend::VULKAN:
			return std::make_unique<VulkanBackend>();
		case Settings::ERenderingBackend::AUTO:
		default:
			// Try Vulkan first, fallback to OpenGL
			try
			{
				return std::make_unique<VulkanBackend>();
			}
			catch (...)
			{
				OVLOG_WARNING("Vulkan backend failed to initialize, falling back to OpenGL");
				return std::make_unique<OpenGLBackend>();
			}
		}
	}
}