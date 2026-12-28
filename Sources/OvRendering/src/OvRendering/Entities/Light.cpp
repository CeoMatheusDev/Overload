/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <bit>
#include <cmath>
#include <format>

#include <OvDebug/Assertion.h>
#include <OvRendering/Entities/Light.h>
#include <baregl/Renderbuffer.h>

namespace
{
	void SetupFramebufferForShadowMapping(
		baregl::Framebuffer& p_framebuffer,
		uint32_t p_resolution
	)
	{
		using namespace baregl::types;
		using namespace baregl::data;
		using namespace OvRendering::Settings;

		const auto renderTexture = std::make_shared<baregl::Texture>(
			ETextureType::TEXTURE_2D,
			std::format(
				"{}/Depth",
				p_framebuffer.GetDebugName()
			)
		);

		TextureDesc renderTextureDesc{
			.width = p_resolution,
			.height = p_resolution,
			.minFilter = ETextureFilteringMode::LINEAR,
			.magFilter = ETextureFilteringMode::LINEAR,
			.horizontalWrap = ETextureWrapMode::CLAMP_TO_BORDER,
			.verticalWrap = ETextureWrapMode::CLAMP_TO_BORDER,
			.internalFormat = EInternalFormat::DEPTH_COMPONENT,
			.useMipMaps = false,
			.mutableDesc = MutableTextureDesc{
				.format = EFormat::DEPTH_COMPONENT,
				.type = EPixelDataType::FLOAT
			}
		};

		renderTexture->Allocate(renderTextureDesc);
		renderTexture->SetBorderColor(baregl::math::Vec4{0.0f, 0.0f, 0.0f});
		p_framebuffer.Attach<baregl::Texture>(renderTexture, EFramebufferAttachment::DEPTH);
		p_framebuffer.Validate();
		p_framebuffer.SetTargetDrawBuffer(std::nullopt);
		p_framebuffer.SetTargetReadBuffer(std::nullopt);
	}

	uint32_t Pack(uint8_t c0, uint8_t c1, uint8_t c2, uint8_t c3)
	{
		return (c0 << 24) | (c1 << 16) | (c2 << 8) | c3;
	}

	uint32_t Pack(const OvMaths::FVector3& p_toPack)
	{
		OVASSERT(
			p_toPack.x >= 0.f && p_toPack.x <= 1.f &&
			p_toPack.y >= 0.f && p_toPack.y <= 1.f &&
			p_toPack.z >= 0.f && p_toPack.z <= 1.f,
			"Cannot pack color vector, one of its component is out of range [0;1]!"
		);
		
		return Pack(static_cast<uint8_t>(p_toPack.x * 255.f), static_cast<uint8_t>(p_toPack.y * 255.f), static_cast<uint8_t>(p_toPack.z * 255.f), 0);
	}

	OvRendering::Entities::Camera CreateCamera(
		const OvRendering::Entities::Light& p_light,
		const OvRendering::Data::FrameDescriptor& p_frameDescriptor
	)
	{
		OVASSERT(
			!p_light.shadowFollowCamera || p_frameDescriptor.camera.has_value(),
			"Cannot create a camera for the light, no camera found in the frame descriptor!"
		);

		auto lightPosition =
			p_light.shadowFollowCamera ?
			p_frameDescriptor.camera->transform->GetWorldPosition() + OvMaths::FVector3::Up * p_light.shadowAreaSize :  // offsets the camera position be positioned on the top plane of the effect area
			p_light.transform->GetWorldPosition();

		auto orthoSize = p_light.shadowAreaSize;
		auto farPlane = p_light.shadowAreaSize * 2.0f; // x2 because the light will be positioned on the top plane of the effect area (above the camera)

		if (p_light.shadowFollowCamera && p_frameDescriptor.camera.has_value())
		{
			const auto& viewCamera = p_frameDescriptor.camera.value();
			const auto lightRight = p_light.transform->GetWorldRight();
			const auto lightUp = p_light.transform->GetWorldUp();
			const auto lightForward = p_light.transform->GetWorldForward();

			if (viewCamera.GetProjectionMode() == OvRendering::Settings::EProjectionMode::PERSPECTIVE)
			{
				const auto& camPos = viewCamera.transform->GetWorldPosition();
				const auto camRight = viewCamera.transform->GetWorldRight();
				const auto camUp = viewCamera.transform->GetWorldUp();
				const auto camForward = viewCamera.transform->GetWorldForward();

				const float aspect = p_frameDescriptor.renderHeight > 0 ?
					static_cast<float>(p_frameDescriptor.renderWidth) / static_cast<float>(p_frameDescriptor.renderHeight) :
					1.0f;
				const float tanHalfFov = std::tan(viewCamera.GetFov() * 0.5f * 3.14159265f / 180.0f);
				const float maxDistance = std::min(viewCamera.GetFar(), std::max(p_light.shadowAreaSize * 2.0f, viewCamera.GetNear()));

				float neededHalfExtent = 0.0f;
				float maxDepth = 0.0f;

				const float distances[2] = { viewCamera.GetNear(), maxDistance };
				for (const float distance : distances)
				{
					const float halfHeight = distance * tanHalfFov;
					const float halfWidth = halfHeight * aspect;
					const auto center = camPos + camForward * distance;

					for (const float rightSign : { -1.0f, 1.0f })
					{
						for (const float upSign : { -1.0f, 1.0f })
						{
							const auto corner = center + camRight * (rightSign * halfWidth) + camUp * (upSign * halfHeight);
							const auto rel = corner - lightPosition;
							neededHalfExtent = std::max(neededHalfExtent, std::max(
								std::abs(OvMaths::FVector3::Dot(rel, lightRight)),
								std::abs(OvMaths::FVector3::Dot(rel, lightUp))));
							maxDepth = std::max(maxDepth, OvMaths::FVector3::Dot(rel, lightForward));
						}
					}
				}

				// Grow (never shrink) the ortho box so the whole visible frustum
				// slice fits inside it: with wide FOVs or small shadow areas the
				// configured box used to clip shadows at the screen edges. The
				// grown size is quantized to quarter steps of the configured
				// size so the texel grid doesn't shift constantly while moving.
				const float sizeStep = p_light.shadowAreaSize * 0.25f;
				if (sizeStep > 0.0f && neededHalfExtent * 1.1f > orthoSize)
				{
					orthoSize = std::ceil(neededHalfExtent * 1.1f / sizeStep) * sizeStep;
				}

				farPlane = std::max(farPlane, maxDepth * 1.05f + 1.0f);
			}

			// Texel snapping: quantize the shadow camera position to whole
			// shadow texels (along the light axes). Without this, shadows
			// swim/shimmer whenever the view camera moves by sub-texel
			// amounts, since texels never align with the geometry.
			const float texelWorldSize = (2.0f * orthoSize) / static_cast<float>(std::max<int32_t>(p_light.shadowMapResolution, 1));
			if (texelWorldSize > 0.0f)
			{
				for (const auto& axis : { lightRight, lightUp })
				{
					const float coord = OvMaths::FVector3::Dot(lightPosition, axis);
					const float snapped = std::round(coord / texelWorldSize) * texelWorldSize;
					lightPosition += axis * (snapped - coord);
				}
			}
		}

		OvRendering::Entities::Camera lightCamera;
		lightCamera.SetNear(0.1f);
		lightCamera.SetFar(std::max(farPlane, 0.2f));
		lightCamera.SetSize(orthoSize);
		lightCamera.SetProjectionMode(OvRendering::Settings::EProjectionMode::ORTHOGRAPHIC);
		lightCamera.SetPosition(lightPosition);
		lightCamera.SetRotation(p_light.transform->GetWorldRotation()); // keep the forward from the directional light
		lightCamera.CacheMatrices(p_light.shadowMapResolution, p_light.shadowMapResolution);

		return lightCamera;
	}
}

void OvRendering::Entities::Light::PrepareForShadowRendering(const OvRendering::Data::FrameDescriptor& p_frameDescriptor)
{
	OVASSERT(type == Settings::ELightType::DIRECTIONAL, "Cannot prepare shadow buffer for a non directional light! (not supported yet)");

	shadowCamera = CreateCamera(*this, p_frameDescriptor);

	if (!shadowBuffer)
	{
		shadowBuffer = std::make_unique<baregl::Framebuffer>("DirectionalShadow");
		SetupFramebufferForShadowMapping(*shadowBuffer, static_cast<uint32_t>(shadowMapResolution));
	}
	else
	{
		shadowBuffer->Resize(shadowMapResolution, shadowMapResolution);
	}

	lightSpaceMatrix =
		shadowCamera->GetProjectionMatrix() *
		shadowCamera->GetViewMatrix();

	OVASSERT(IsSetupForShadowRendering(), "Light failed to setup for shadow rendering!");
}

bool OvRendering::Entities::Light::IsSetupForShadowRendering() const
{
	return
		shadowCamera.has_value() &&
		shadowBuffer &&
		lightSpaceMatrix.has_value();
}

OvMaths::FMatrix4 OvRendering::Entities::Light::GenerateMatrix() const
{
	OvMaths::FMatrix4 result;

	auto position = transform.Get().GetWorldPosition();
	result.data[0] = position.x;
	result.data[1] = position.y;
	result.data[2] = position.z;

	auto forward = transform.Get().GetWorldForward();
	result.data[4] = forward.x;
	result.data[5] = forward.y;
	result.data[6] = forward.z;

	result.data[8] = std::bit_cast<float>(Pack(color));

	result.data[12] = static_cast<float>(type);
	result.data[13] = cutoff;
	result.data[14] = outerCutoff;

	result.data[3] = constant;
	result.data[7] = linear;
	result.data[9] = castShadows ? 1.0f : 0.0f;
	result.data[11] = quadratic;
	result.data[15] = intensity;

	return result;
}

float CalculateLuminosity(float p_constant, float p_linear, float p_quadratic, float p_intensity, float p_distance)
{
	auto attenuation = (p_constant + p_linear * p_distance + p_quadratic * (p_distance * p_distance));
	return (1.0f / attenuation) * std::abs(p_intensity);
}

float CalculatePointLightRadius(float p_constant, float p_linear, float p_quadratic, float p_intensity)
{
	constexpr float threshold = 1 / 255.0f;
	constexpr float step = 1.0f;

	float distance = 0.0f;

	#define TRY_GREATER(value)\
	else if (CalculateLuminosity(p_constant, p_linear, p_quadratic, p_intensity, value) > threshold)\
	{\
		distance = value;\
	}

	#define TRY_LESS(value, newValue)\
	else if (CalculateLuminosity(p_constant, p_linear, p_quadratic, p_intensity, value) < threshold)\
	{\
		distance = newValue;\
	}

	// Prevents infinite while true. If a light has a bigger radius than 10000 we ignore it and make it infinite
	if (CalculateLuminosity(p_constant, p_linear, p_quadratic, p_intensity, 1000.0f) > threshold)
	{
		return std::numeric_limits<float>::infinity();
	}
	TRY_LESS(20.0f, 0.0f)
	TRY_GREATER(750.0f)
	TRY_LESS(50.0f, 20.0f + step)
	TRY_LESS(100.0f, 50.0f + step)
	TRY_GREATER(500.0f)
	TRY_GREATER(250.0f)

	while (true)
	{
		if (CalculateLuminosity(p_constant, p_linear, p_quadratic, p_intensity, distance) < threshold) // If the light has a very low luminosity for the given distance, we consider the current distance as the light radius
		{
			return distance;
		}
		else
		{
			distance += step;
		}
	}
}

float CalculateAmbientBoxLightRadius(const OvMaths::FVector3& p_position, const OvMaths::FVector3& p_size)
{
	return OvMaths::FVector3::Distance(p_position, p_position + p_size);
}

float OvRendering::Entities::Light::CalculateEffectRange() const
{
	switch (type)
	{
	case Settings::ELightType::POINT:
	case Settings::ELightType::SPOT: return CalculatePointLightRadius(constant, linear, quadratic, intensity);
	case Settings::ELightType::AMBIENT_BOX: return CalculateAmbientBoxLightRadius(transform.Get().GetWorldPosition(), {constant, linear, quadratic});
	case Settings::ELightType::AMBIENT_SPHERE: return constant;
	default: return std::numeric_limits<float>::infinity();
	}
}
