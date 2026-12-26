/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <string>

#include <OvRendering/Context/Driver.h>

#include <OvCore/Rendering/SkinningDrawableDescriptor.h>
#include <OvCore/Rendering/SkinningRenderFeature.h>
#include <OvCore/Rendering/SkinningUtils.h>

namespace
{
	const std::string kSkinningFeatureName{ OvCore::Rendering::SkinningUtils::kFeatureName };
}

OvCore::Rendering::SkinningRenderFeature::SkinningRenderFeature(
	OvRendering::Core::CompositeRenderer& p_renderer,
	OvRendering::Features::EFeatureExecutionPolicy p_executionPolicy,
	uint32_t p_bufferBindingPoint
) :
	ARenderFeature(p_renderer, p_executionPolicy),
	m_bufferBindingPoint(p_bufferBindingPoint)
{
	// Skinning palettes are uploaded through the driver global buffers
	// (set 1, binding 9), triple-buffered by frame slot.
}

uint32_t OvCore::Rendering::SkinningRenderFeature::GetBufferBindingPoint() const
{
	return m_bufferBindingPoint;
}

void OvCore::Rendering::SkinningRenderFeature::OnBeginFrame(const OvRendering::Data::FrameDescriptor& p_frameDescriptor)
{
	(void)p_frameDescriptor;
	m_skinningBufferIndex = (m_skinningBufferIndex + 1) % kSkinningBufferRingSize;

	m_lastUploaded = {};
	m_bound = {};
}

void OvCore::Rendering::SkinningRenderFeature::OnEndFrame()
{
	m_bound = {};
}

void OvCore::Rendering::SkinningRenderFeature::OnBeforeDraw(
	OvRendering::Data::PipelineState& p_pso,
	const OvRendering::Entities::Drawable& p_drawable
)
{
	(void)p_pso;

	OvTools::Utils::OptRef<const SkinningDrawableDescriptor> skinningDescriptor;
	const bool hasSkinningDescriptor = p_drawable.TryGetDescriptor<SkinningDrawableDescriptor>(skinningDescriptor);

	const bool usesSkinningVariant =
		(p_drawable.featureSetOverride.has_value() && p_drawable.featureSetOverride->contains(kSkinningFeatureName)) ||
		(p_drawable.material.has_value() && p_drawable.material->GetFeatures().contains(kSkinningFeatureName));

	if (!usesSkinningVariant)
	{
		return;
	}

	if (!hasSkinningDescriptor ||
		!skinningDescriptor->matrices ||
		skinningDescriptor->count == 0)
	{
		BindIdentityPalette();
		return;
	}

	const bool mustUpload =
		m_lastUploaded.ptr != skinningDescriptor->matrices ||
		m_lastUploaded.count != skinningDescriptor->count ||
		m_lastUploaded.poseVersion != skinningDescriptor->poseVersion;

	if (mustUpload)
	{
		const auto uploadSize = static_cast<uint64_t>(skinningDescriptor->count) * sizeof(OvMaths::FMatrix4);

		if (auto* driver = OvRendering::Context::Driver::GetInstance())
		{
			driver->UploadGlobalBuffer(
				OvRendering::Context::Driver::kGlobalBindingSkinningSSBO,
				VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				skinningDescriptor->matrices,
				uploadSize
			);
		}

		m_lastUploaded = { skinningDescriptor->matrices, skinningDescriptor->count, skinningDescriptor->poseVersion };
	}

	const bool mustBindSkinningPalette =
		m_bound.type != EBoundPalette::SKINNING ||
		m_bound.ptr != skinningDescriptor->matrices ||
		m_bound.count != skinningDescriptor->count ||
		m_bound.poseVersion != skinningDescriptor->poseVersion;

	if (mustBindSkinningPalette)
	{
		// Already uploaded above (or in a previous draw of this frame):
		// the global descriptor set points at the current frame slot buffer.
		m_bound = { EBoundPalette::SKINNING, skinningDescriptor->matrices, skinningDescriptor->count, skinningDescriptor->poseVersion };
	}
}

void OvCore::Rendering::SkinningRenderFeature::BindIdentityPalette() const
{
	if (m_bound.type != EBoundPalette::IDENTITY)
	{
		const auto identity = OvMaths::FMatrix4::Transpose(OvMaths::FMatrix4::Identity);

		if (auto* driver = OvRendering::Context::Driver::GetInstance())
		{
			driver->UploadGlobalBuffer(
				OvRendering::Context::Driver::kGlobalBindingSkinningSSBO,
				VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				&identity,
				sizeof(identity)
			);
		}

		m_bound = { EBoundPalette::IDENTITY };
	}
}
