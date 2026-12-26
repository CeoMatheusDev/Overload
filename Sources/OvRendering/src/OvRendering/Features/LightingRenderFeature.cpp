/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cmath>

#include "OvRendering/Features/LightingRenderFeature.h"
#include "OvRendering/Context/Driver.h"
#include "OvRendering/Core/CompositeRenderer.h"

OvRendering::Features::LightingRenderFeature::LightingRenderFeature(
	Core::CompositeRenderer& p_renderer,
	OvRendering::Features::EFeatureExecutionPolicy p_executionPolicy,
	uint32_t p_bufferBindingPoint
) :
	ARenderFeature(p_renderer, p_executionPolicy),
	m_bufferBindingPoint(p_bufferBindingPoint)
{
	// The light SSBO is uploaded through the driver global buffers (set 1, binding 8).
}

bool IsLightInFrustum(const OvRendering::Entities::Light& p_light, const OvRendering::Data::Frustum& p_frustum)
{
	const auto& position = p_light.transform->GetWorldPosition();
	const auto effectRange = p_light.CalculateEffectRange();

	// We always consider lights that have an +inf range (Not necessary to test if they are in frustum)
	const bool isOmniscientLight = std::isinf(effectRange);

	return
		isOmniscientLight ||
		p_frustum.SphereInFrustum(position.x, position.y, position.z, effectRange);
}

void OvRendering::Features::LightingRenderFeature::Bind() const
{
	// Global buffers are bound through descriptor sets by the driver:
	// nothing to do here (the upload happened in OnBeginFrame).
}

uint32_t OvRendering::Features::LightingRenderFeature::GetBufferBindingPoint() const
{
	return m_bufferBindingPoint;
}

void OvRendering::Features::LightingRenderFeature::OnBeginFrame(const Data::FrameDescriptor& p_frameDescriptor)
{
	OVASSERT(m_renderer.HasDescriptor<LightingDescriptor>(), "Cannot find LightingDescriptor attached to this renderer");

	auto& lightDescriptor = m_renderer.GetDescriptor<LightingDescriptor>();
	auto& frameDescriptor = m_renderer.GetFrameDescriptor();

	std::vector<OvMaths::FMatrix4> lightMatrices;
	lightMatrices.reserve(lightDescriptor.lights.size());

	auto frustum = lightDescriptor.frustumOverride ?
		lightDescriptor.frustumOverride :
		frameDescriptor.camera->GetLightFrustum();

	for (auto light : lightDescriptor.lights)
	{
		if (!frustum || IsLightInFrustum(light.get(), frustum.value()))
		{
			lightMatrices.push_back(light.get().GenerateMatrix());
		}
	}

	if (auto* driver = Context::Driver::GetInstance())
	{
		const uint64_t byteSize = static_cast<uint64_t>(lightMatrices.size()) * sizeof(OvMaths::FMatrix4);
		if (byteSize > 0)
		{
			driver->UploadGlobalBuffer(
				Context::Driver::kGlobalBindingLightsSSBO,
				VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				lightMatrices.data(),
				byteSize
			);
		}
	}

	Bind();
}

void OvRendering::Features::LightingRenderFeature::OnEndFrame()
{
	// Nothing to unbind: the global descriptor set stays bound for the whole frame.
}
