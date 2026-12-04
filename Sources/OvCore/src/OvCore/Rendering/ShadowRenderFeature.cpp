/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <tracy/Tracy.hpp>

#include <OvCore/ECS/Components/CMaterialRenderer.h>
#include <OvCore/Rendering/ShadowRenderFeature.h>
#include <OvCore/Rendering/ShadowLight.h>
#include <OvDebug/Logger.h>
#include <OvRendering/Features/LightingRenderFeature.h>


OvCore::Rendering::ShadowRenderFeature::ShadowRenderFeature(
	OvRendering::Core::CompositeRenderer& p_renderer,
	OvRendering::Features::EFeatureExecutionPolicy p_executionPolicy
) :
	ARenderFeature(p_renderer, p_executionPolicy)
{
}

void OvCore::Rendering::ShadowRenderFeature::OnBeforeDraw(OvRendering::Data::PipelineState& p_pso, const OvRendering::Entities::Drawable& p_drawable)
{
	ZoneScoped;

	auto& material = p_drawable.material.value();

	// Skip materials that aren't properly set to receive shadows.
	if (!material.IsShadowReceiver() || !material.HasProperty("_ShadowMap") || !material.HasProperty("_LightSpaceMatrix"))
	{
		return;
	}

	OVASSERT(m_renderer.HasDescriptor<OvRendering::Features::LightingRenderFeature::LightingDescriptor>(), "Cannot find LightingDescriptor attached to this renderer");

	auto& lightDescriptor = m_renderer.GetDescriptor<OvRendering::Features::LightingRenderFeature::LightingDescriptor>();

	if (const auto* light = SelectShadowLight(lightDescriptor.lights))
	{
		OVASSERT(light->IsSetupForShadowRendering(), "This light isn't setup for shadow rendering");
		const auto shadowTex = light->shadowBuffer->GetAttachment<baregl::Texture>(
			baregl::types::EFramebufferAttachment::DEPTH
		);
		material.SetProperty("_ShadowMap", &shadowTex.value().get(), true);
		material.SetProperty("_LightSpaceMatrix", light->lightSpaceMatrix.value(), true);
	}
}
