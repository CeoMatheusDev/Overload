/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cstdint>
#include <tracy/Tracy.hpp>

#include <OvDebug/Logger.h>
#include <OvDebug/Assertion.h>

#include <OvRendering/Context/Driver.h>
#include <OvRendering/Backend/RenderingBackend.h>
#include <OvRendering/Backend/RenderingBackendFactory.h>

namespace OvRendering::Context
{
	Driver::Driver(const Settings::DriverSettings& p_driverSettings)
	{
		m_backend = Backend::CreateBackend(p_driverSettings.backend);
		m_backend->Initialize(p_driverSettings);
	}

	Driver::~Driver()
	{
		m_backend.reset();
	}

	void Driver::OnFrameCompleted()
	{
		m_backend->OnFrameCompleted();
	}

	void Driver::SetViewport(uint32_t p_x, uint32_t p_y, uint32_t p_width, uint32_t p_height)
	{
		m_backend->SetViewport(p_x, p_y, p_width, p_height);
	}

	void Driver::Clear(
		bool p_colorBuffer,
		bool p_depthBuffer,
		bool p_stencilBuffer,
		const OvMaths::FVector4& p_color
	)
	{
		m_backend->Clear(p_colorBuffer, p_depthBuffer, p_stencilBuffer, p_color);
	}

	void Driver::Draw(
		Data::PipelineState p_pso,
		const Resources::IMesh& p_mesh,
		baregl::types::EPrimitiveMode p_primitiveMode,
		uint32_t p_instances
	)
	{
		m_backend->Draw(p_pso, p_mesh, p_primitiveMode, p_instances);
	}

	Data::PipelineState Driver::CreatePipelineState() const
	{
		return m_backend->CreatePipelineState();
	}

	std::string_view Driver::GetVendor() const
	{
		return m_backend->GetVendor();
	}

	std::string_view Driver::GetHardware() const
	{
		return m_backend->GetHardware();
	}

	std::string_view Driver::GetVersion() const
	{
		return m_backend->GetVersion();
	}

	std::string_view Driver::GetShadingLanguageVersion() const
	{
		return m_backend->GetShadingLanguageVersion();
	}

	Settings::ERenderingBackend Driver::GetBackendType() const
	{
		return m_backend->GetBackendType();
	}
}