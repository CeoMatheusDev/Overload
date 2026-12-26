/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cstring>

#include <tracy/Tracy.hpp>

#include <OvCore/Rendering/EngineBufferRenderFeature.h>
#include <OvCore/Rendering/EngineDrawableDescriptor.h>
#include <OvRendering/Context/Driver.h>
#include <OvRendering/Core/CompositeRenderer.h>


OvCore::Rendering::EngineBufferRenderFeature::EngineBufferRenderFeature(
	OvRendering::Core::CompositeRenderer& p_renderer,
	OvRendering::Features::EFeatureExecutionPolicy p_executionPolicy
) :
	ARenderFeature(p_renderer, p_executionPolicy),
	m_startTime(std::chrono::high_resolution_clock::now())
{
}

void OvCore::Rendering::EngineBufferRenderFeature::SetCamera(const OvRendering::Entities::Camera& p_camera)
{
	m_uboData.viewMatrix = OvMaths::FMatrix4::Transpose(p_camera.GetViewMatrix());
	m_uboData.projectionMatrix = OvMaths::FMatrix4::Transpose(p_camera.GetProjectionMatrix());
	m_uboData.viewPosition = p_camera.GetPosition();

	UploadUBO();
}

void OvCore::Rendering::EngineBufferRenderFeature::OnBeginFrame(const OvRendering::Data::FrameDescriptor& p_frameDescriptor)
{
	OVASSERT(p_frameDescriptor.camera.has_value(), "Camera is not set in the frame descriptor");

	auto currentTime = std::chrono::high_resolution_clock::now();
	auto elapsedTime = std::chrono::duration_cast<std::chrono::duration<float>>(currentTime - m_startTime);

	m_uboData.viewMatrix = OvMaths::FMatrix4::Transpose(p_frameDescriptor.camera->GetViewMatrix());
	m_uboData.projectionMatrix = OvMaths::FMatrix4::Transpose(p_frameDescriptor.camera->GetProjectionMatrix());
	m_uboData.viewPosition = p_frameDescriptor.camera->GetPosition();
	m_uboData.elapsedTime = elapsedTime.count();

	UploadUBO();
}

void OvCore::Rendering::EngineBufferRenderFeature::OnEndFrame()
{
	// Global descriptor sets stay bound for the whole frame in Vulkan.
}

void OvCore::Rendering::EngineBufferRenderFeature::OnBeforeDraw(OvRendering::Data::PipelineState& p_pso, const OvRendering::Entities::Drawable& p_drawable)
{
	ZoneScoped;
	(void)p_pso;

	OvTools::Utils::OptRef<const EngineDrawableDescriptor> descriptor;

	if (p_drawable.TryGetDescriptor<EngineDrawableDescriptor>(descriptor))
	{
		m_uboData.modelMatrix = OvMaths::FMatrix4::Transpose(descriptor->modelMatrix);
		m_uboData.userMatrix = descriptor->userMatrix;

		UploadUBO();
	}
}

void OvCore::Rendering::EngineBufferRenderFeature::UploadUBO()
{
	if (auto* driver = OvRendering::Context::Driver::GetInstance())
	{
		driver->UploadGlobalBuffer(
			OvRendering::Context::Driver::kGlobalBindingEngineUBO,
			VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			&m_uboData,
			sizeof(m_uboData)
		);
	}
}
