/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <format>

#include <OvCore/Rendering/PingPongFramebuffer.h>

OvCore::Rendering::PingPongFramebuffer::PingPongFramebuffer(std::string_view p_debugName) :
	CircularIterator<OvRendering::Graphics::Framebuffer, 2>(m_framebuffers),
	m_framebuffers{
		OvRendering::Graphics::Framebuffer{std::format("{}PingPong{}", p_debugName, 0)},
		OvRendering::Graphics::Framebuffer{std::format("{}PingPong{}", p_debugName, 1)}
	}
{

}

std::array<OvRendering::Graphics::Framebuffer, 2>& OvCore::Rendering::PingPongFramebuffer::GetFramebuffers()
{
	return m_framebuffers;
}
