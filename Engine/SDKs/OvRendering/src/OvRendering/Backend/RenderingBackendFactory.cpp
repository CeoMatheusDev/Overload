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
			OVLOG_WARNING("The Vulkan backend is experimental and does not draw anything yet");
			return std::make_unique<VulkanBackend>();
		case Settings::ERenderingBackend::AUTO:
		default:
			// AUTO stays on OpenGL until Vulkan can render: meshes, textures,
			// shaders and framebuffers are still implemented with baregl.
			return std::make_unique<OpenGLBackend>();
		}
	}
}