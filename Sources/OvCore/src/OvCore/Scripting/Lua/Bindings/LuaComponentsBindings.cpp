/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cmath>

#include <sol/sol.hpp>

#include <OvCore/ECS/Actor.h>
#include <OvRendering/Geometry/BoundingSphere.h>  
#include <OvCore/ECS/Components/CAmbientBoxLight.h>  
#include <OvCore/ECS/Components/CAmbientSphereLight.h>  
#include <OvCore/ECS/Components/CAudioListener.h>  
#include <OvCore/ECS/Components/CAudioSource.h>  
#include <OvCore/ECS/Components/CCamera.h>  
#include <OvCore/ECS/Components/CDirectionalLight.h>  
#include <OvCore/ECS/Components/CMaterialRenderer.h>  
#include <OvCore/ECS/Components/CModelRenderer.h>  
#include <OvCore/ECS/Components/CPhysicalBox.h>  
#include <OvCore/ECS/Components/CPhysicalCapsule.h>  
#include <OvCore/ECS/Components/CPhysicalCylinder.h>
#include <OvCore/ECS/Components/CPhysicalPlane.h>
#include <OvCore/ECS/Components/CPhysicalSphere.h>  
#include <OvCore/ECS/Components/CPointLight.h>  
#include <OvCore/ECS/Components/CPostProcessStack.h>  
#include <OvCore/ECS/Components/CReflectionProbe.h>  
#include <OvCore/ECS/Components/CSkinnedMeshRenderer.h>  
#include <OvCore/ECS/Components/CSpotLight.h>  
#include <OvCore/ECS/Components/CTransform.h>

void BindLuaComponents(sol::state& p_luaState)
{
	using namespace OvMaths;
	using namespace OvCore::ECS;
	using namespace OvCore::ECS::Components;

	p_luaState.new_usertype<AComponent>("Component",
		"GetOwner", [](AComponent& p_component) -> Actor& { return p_component.owner; }
	);

	p_luaState.new_usertype<CTransform>("Transform",
		sol::base_classes, sol::bases<AComponent>(),
		"SetPosition", &CTransform::SetLocalPosition,
		"SetRotation", &CTransform::SetLocalRotation,
		"SetScale", &CTransform::SetLocalScale,
		"SetLocalPosition", &CTransform::SetLocalPosition,
		"SetLocalRotation", &CTransform::SetLocalRotation,
		"SetLocalScale", &CTransform::SetLocalScale,
		"SetWorldPosition", &CTransform::SetWorldPosition,
		"SetWorldRotation", &CTransform::SetWorldRotation,
		"SetWorldScale", &CTransform::SetWorldScale,
		"GetPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldPosition(); },
		"GetRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetWorldRotation(); },
		"GetScale", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldScale(); },
		"GetLocalPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetLocalPosition(); },
		"GetLocalRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetLocalRotation(); },
		"GetLocalScale", [](CTransform& p_this) -> FVector3 { return p_this.GetLocalScale(); },
		"GetWorldPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldPosition(); },
		"GetWorldRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetWorldRotation(); },
		"GetWorldScale", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldScale(); },
		"GetForward", &CTransform::GetWorldForward,
		"GetUp", &CTransform::GetWorldUp,
		"GetRight", &CTransform::GetWorldRight,
		"GetLocalForward", &CTransform::GetLocalForward,
		"GetLocalUp", &CTransform::GetLocalUp,
		"GetLocalRight", &CTransform::GetLocalRight,
		"GetWorldForward", &CTransform::GetWorldForward,
		"GetWorldUp", &CTransform::GetWorldUp,
		"GetWorldRight", &CTransform::GetWorldRight,
		"SetParent", &CTransform::SetParent,
		"RemoveParent", &CTransform::RemoveParent,
		"HasParent", &CTransform::HasParent,

		/* Convenience helpers */
		// Moves the transform by the given offset in local space
		"Translate", [](CTransform& p_this, const FVector3& p_offset) {
			p_this.SetLocalPosition(p_this.GetLocalPosition() + p_offset);
		},
		// Applies the given rotation in local space (current * rotation)
		"Rotate", [](CTransform& p_this, const FQuaternion& p_rotation) {
			p_this.SetLocalRotation(p_this.GetLocalRotation() * p_rotation);
		},
		// Orients the transform so its forward axis points towards the given world-space target
		"LookAt", [](CTransform& p_this, const FVector3& p_target) {
			const auto direction = p_target - p_this.GetWorldPosition();
			if (FVector3::Length(direction) < 1e-6f)
			{
				return;
			}

			const auto forward = FVector3::Normalize(direction);
			auto up = FVector3::Up;
			if (std::abs(FVector3::Dot(forward, up)) > 0.999f)
			{
				up = FVector3::Right; // Target almost straight up/down: pick another hint
			}

			p_this.SetWorldRotation(FQuaternion::LookAt(forward, up));
		}
	);

	p_luaState.new_enum<OvCore::ECS::Components::CModelRenderer::EFrustumBehaviour>("FrustumBehaviour", {
		{"DISABLED", OvCore::ECS::Components::CModelRenderer::EFrustumBehaviour::DISABLED},
		// {"DEPRECATED_MODEL_BOUNDS", OvCore::ECS::Components::CModelRenderer::EFrustumBehaviour::DEPRECATED_MODEL_BOUNDS},
		{"MESH_BOUNDS", OvCore::ECS::Components::CModelRenderer::EFrustumBehaviour::MESH_BOUNDS},
		{"CUSTOM_BOUNDS", OvCore::ECS::Components::CModelRenderer::EFrustumBehaviour::CUSTOM_BOUNDS}
	});

	p_luaState.new_usertype<OvRendering::Geometry::BoundingSphere>("BoundingSphere",
		sol::constructors<
			OvRendering::Geometry::BoundingSphere(const FVector3&, float)
		>(),
		"position", &OvRendering::Geometry::BoundingSphere::position,
		"radius", &OvRendering::Geometry::BoundingSphere::radius
	);

	p_luaState.new_usertype<CModelRenderer>("ModelRenderer",
		sol::base_classes, sol::bases<AComponent>(),
		"GetModel", &CModelRenderer::GetModel,
		"SetModel", [](CModelRenderer& p_this, OvRendering::Resources::Model* p_model)
		{
			p_this.SetModel(p_model);
		},
		"GetFrustumBehaviour", &CModelRenderer::GetFrustumBehaviour,
		"SetFrustumBehaviour", &CModelRenderer::SetFrustumBehaviour,
		"GetCustomBoundingSphere", &CModelRenderer::GetCustomBoundingSphere,
		"SetCustomBoundingSphere", &CModelRenderer::SetCustomBoundingSphere
	);

	p_luaState.new_enum<OvCore::Rendering::EVisibilityFlags>("VisibilityFlags", {
		{"NONE", OvCore::Rendering::EVisibilityFlags::NONE},
		{"GEOMETRY", OvCore::Rendering::EVisibilityFlags::GEOMETRY},
		{"SHADOW", OvCore::Rendering::EVisibilityFlags::SHADOW},
		{"REFLECTION", OvCore::Rendering::EVisibilityFlags::REFLECTION},
		{"ALL", OvCore::Rendering::EVisibilityFlags::ALL}
	});

	p_luaState.new_usertype<CMaterialRenderer>("MaterialRenderer",
		sol::base_classes, sol::bases<AComponent>(),
		"SetMaterial", &CMaterialRenderer::SetMaterialAtIndex,
		"GetMaterial", &CMaterialRenderer::GetMaterialAtIndex,
		"RemoveMaterialAtIndex", &CMaterialRenderer::RemoveMaterialAtIndex,
		"GetMaterialCount", [](CMaterialRenderer& p_this) {
			uint32_t count = 0;
			for (const auto* material : p_this.GetMaterials())
			{
				if (material)
				{
					++count;
				}
			}
			return count;
		},
		"GetVisibilityFlags", &CMaterialRenderer::GetVisibilityFlags,
		"SetVisibilityFlags", &CMaterialRenderer::SetVisibilityFlags,
		"HasVisibilityFlags", &CMaterialRenderer::HasVisibilityFlags,
		"SetUserMatrixElement", &CMaterialRenderer::SetUserMatrixElement,
		"GetUserMatrixElement", &CMaterialRenderer::GetUserMatrixElement
	);

	p_luaState.new_usertype<CSkinnedMeshRenderer>("SkinnedMeshRenderer",
		sol::base_classes, sol::bases<AComponent>(),
		"GetLayerCount", &CSkinnedMeshRenderer::GetLayerCount,
		"AddLayer", &CSkinnedMeshRenderer::AddLayer,
		"RemoveLayer", &CSkinnedMeshRenderer::RemoveLayer,
		"Play", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Play(p_layer.value_or(0)); },
		"Pause", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Pause(p_layer.value_or(0)); },
		"Stop", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Stop(p_layer.value_or(0)); },
		"IsPlaying", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsPlaying(p_layer.value_or(0)); },
		"SetLooping", [](CSkinnedMeshRenderer& p_this, bool p_value, std::optional<uint32_t> p_layer) { p_this.SetLooping(p_value, p_layer.value_or(0)); },
		"IsLooping", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsLooping(p_layer.value_or(0)); },
		"SetPlaybackSpeed", [](CSkinnedMeshRenderer& p_this, float p_value, std::optional<uint32_t> p_layer) { p_this.SetPlaybackSpeed(p_value, p_layer.value_or(0)); },
		"GetPlaybackSpeed", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetPlaybackSpeed(p_layer.value_or(0)); },
		"SetLayerWeight", [](CSkinnedMeshRenderer& p_this, float p_value, std::optional<uint32_t> p_layer) { p_this.SetLayerWeight(p_value, p_layer.value_or(0)); },
		"GetLayerWeight", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetLayerWeight(p_layer.value_or(0)); },
		"SetMeshBoundsScale", &CSkinnedMeshRenderer::SetMeshBoundsScale,
		"GetMeshBoundsScale", &CSkinnedMeshRenderer::GetMeshBoundsScale,
		"SetTime", [](CSkinnedMeshRenderer& p_this, float p_timeSeconds, std::optional<uint32_t> p_layer) { p_this.SetTime(p_timeSeconds, p_layer.value_or(0)); },
		"GetTime", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetTime(p_layer.value_or(0)); },
		"SetAnimationSourceModel", [](CSkinnedMeshRenderer& p_this, OvRendering::Resources::Model* p_model, std::optional<uint32_t> p_layer) { p_this.SetAnimationSourceModel(p_model, p_layer.value_or(0)); },
		"GetAnimationSourceModel", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetAnimationSourceModel(p_layer.value_or(0)); },
		"IsAnimationSourceCompatible", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsAnimationSourceCompatible(p_layer.value_or(0)); },
		"GetAnimationCount", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetAnimationCount(p_layer.value_or(0)); },
		"GetAnimationName", [](CSkinnedMeshRenderer& p_this, uint32_t p_index, std::optional<uint32_t> p_layer) { return p_this.GetAnimationName(p_index, p_layer.value_or(0)); },
		"SetAnimation", sol::overload(
			[](CSkinnedMeshRenderer& p_this, const std::string& p_name, std::optional<uint32_t> p_layer)
			{
				return p_this.SetAnimation(p_name, p_layer.value_or(0));
			},
			[](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_index, std::optional<uint32_t> p_layer)
			{
				return p_this.SetAnimation(p_index, p_layer.value_or(0));
			}
		),
		"GetActiveAnimationIndex", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetActiveAnimationIndex(p_layer.value_or(0)); },
		"GetActiveAnimationName", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetActiveAnimationName(p_layer.value_or(0)); },
		"GetBoneCount", &CSkinnedMeshRenderer::GetBoneCount,
		"GetBoneName", &CSkinnedMeshRenderer::GetBoneName,
		"GetBoneIndex", &CSkinnedMeshRenderer::GetBoneIndex,
		"GetBoneLocalPosition", &CSkinnedMeshRenderer::GetBoneLocalPosition,
		"GetBoneLocalRotation", &CSkinnedMeshRenderer::GetBoneLocalRotation,
		"GetBoneLocalScale", &CSkinnedMeshRenderer::GetBoneLocalScale,
		"GetBoneGlobalPosition", &CSkinnedMeshRenderer::GetBoneGlobalPosition,
		"GetBoneGlobalRotation", &CSkinnedMeshRenderer::GetBoneGlobalRotation,
		"GetBoneGlobalScale", &CSkinnedMeshRenderer::GetBoneGlobalScale,
		"SetBoneLocalPosition", &CSkinnedMeshRenderer::SetBoneLocalPosition,
		"SetBoneLocalRotation", &CSkinnedMeshRenderer::SetBoneLocalRotation,
		"SetBoneLocalScale", &CSkinnedMeshRenderer::SetBoneLocalScale
	);

	p_luaState.new_enum<OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode>("CollisionDetectionMode", {
		{"DISCRETE", OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode::DISCRETE},
		{"CONTINUOUS", OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode::CONTINUOUS}
	});

	p_luaState.new_usertype<CPhysicalObject>("PhysicalObject",
		sol::base_classes, sol::bases<AComponent>(),
		"GetMass", &CPhysicalObject::GetMass,
		"SetMass", &CPhysicalObject::SetMass,
		"GetFriction", &CPhysicalObject::GetFriction,
		"SetFriction", &CPhysicalObject::SetFriction,
		"GetBounciness", &CPhysicalObject::GetBounciness,
		"SetBounciness", &CPhysicalObject::SetBounciness,
		"SetLinearVelocity", &CPhysicalObject::SetLinearVelocity,
		"SetAngularVelocity", &CPhysicalObject::SetAngularVelocity,
		"GetLinearVelocity", &CPhysicalObject::GetLinearVelocity,
		"GetAngularVelocity", &CPhysicalObject::GetAngularVelocity,
		"SetLinearFactor", &CPhysicalObject::SetLinearFactor,
		"SetAngularFactor", &CPhysicalObject::SetAngularFactor,
		"GetLinearFactor", &CPhysicalObject::GetLinearFactor,
		"GetAngularFactor", &CPhysicalObject::GetAngularFactor,
		"IsTrigger", &CPhysicalObject::IsTrigger,
		"SetTrigger", &CPhysicalObject::SetTrigger,
		"AddForce", &CPhysicalObject::AddForce,
		"AddTorque", &CPhysicalObject::AddTorque,
		"AddImpulse", &CPhysicalObject::AddImpulse,
		"AddImpulseAtPosition", &CPhysicalObject::AddImpulseAtPosition,
		"WakeUp", &CPhysicalObject::WakeUp,
		"ClearForces", &CPhysicalObject::ClearForces,
		"SetCollisionDetectionMode", &CPhysicalObject::SetCollisionDetectionMode,
		"GetCollisionMode", &CPhysicalObject::GetCollisionDetectionMode,
		"SetKinematic", &CPhysicalObject::SetKinematic,
		"IsKinematic", &CPhysicalObject::IsKinematic,
		"GetLinearDamping", &CPhysicalObject::GetLinearDamping,
		"SetLinearDamping", &CPhysicalObject::SetLinearDamping,
		"GetAngularDamping", &CPhysicalObject::GetAngularDamping,
		"SetAngularDamping", &CPhysicalObject::SetAngularDamping,
		"GetGravityScale", &CPhysicalObject::GetGravityScale,
		"SetGravityScale", &CPhysicalObject::SetGravityScale,
		"GetCollisionGroup", &CPhysicalObject::GetCollisionGroup,
		"SetCollisionGroup", &CPhysicalObject::SetCollisionGroup,
		"GetCollisionMask", &CPhysicalObject::GetCollisionMask,
		"SetCollisionMask", &CPhysicalObject::SetCollisionMask,
		"IsSleeping", &CPhysicalObject::IsSleeping
	);

	p_luaState.new_usertype<CPhysicalBox>("PhysicalBox",
		sol::base_classes, sol::bases<CPhysicalObject>(),
		"GetSize", &CPhysicalBox::GetSize,
		"SetSize", &CPhysicalBox::SetSize
	);

	p_luaState.new_usertype<CPhysicalSphere>("PhysicalSphere",
		sol::base_classes, sol::bases<CPhysicalObject>(),
		"GetRadius", &CPhysicalSphere::GetRadius,
		"SetRadius", &CPhysicalSphere::SetRadius
	);

	p_luaState.new_usertype<CPhysicalCapsule>("PhysicalCapsule",
		sol::base_classes, sol::bases<CPhysicalObject>(),
		"GetRadius", &CPhysicalCapsule::GetRadius,
		"SetRadius", &CPhysicalCapsule::SetRadius,
		"GetHeight", &CPhysicalCapsule::GetHeight,
		"SetHeight", &CPhysicalCapsule::SetHeight
	);

	p_luaState.new_usertype<CPhysicalCylinder>("PhysicalCylinder",
		sol::base_classes, sol::bases<CPhysicalObject>(),
		"GetRadius", &CPhysicalCylinder::GetRadius,
		"SetRadius", &CPhysicalCylinder::SetRadius,
		"GetHeight", &CPhysicalCylinder::GetHeight,
		"SetHeight", &CPhysicalCylinder::SetHeight
	);

	p_luaState.new_usertype<CPhysicalPlane>("PhysicalPlane",
		sol::base_classes, sol::bases<CPhysicalObject>()
	);

	p_luaState.new_enum<OvRendering::Settings::EProjectionMode>("ProjectionMode", {
		{"ORTHOGRAPHIC", OvRendering::Settings::EProjectionMode::ORTHOGRAPHIC},
		{"PERSPECTIVE", OvRendering::Settings::EProjectionMode::PERSPECTIVE}
		});

	p_luaState.new_usertype<CCamera>("Camera",
		sol::base_classes, sol::bases<AComponent>(),
		"GetFov", &CCamera::GetFov,
		"GetSize", &CCamera::GetSize,
		"GetNear", &CCamera::GetNear,
		"GetFar", &CCamera::GetFar,
		"GetClearColor", &CCamera::GetClearColor,
		"SetFov", &CCamera::SetFov,
		"SetSize", &CCamera::SetSize,
		"SetNear", &CCamera::SetNear,
		"SetFar", &CCamera::SetFar,
		"SetClearColor", &CCamera::SetClearColor,
		"HasFrustumGeometryCulling", &CCamera::HasFrustumGeometryCulling,
		"HasFrustumLightCulling", &CCamera::HasFrustumLightCulling,
		"GetProjectionMode", &CCamera::GetProjectionMode,
		"SetFrustumGeometryCulling", &CCamera::SetFrustumGeometryCulling,
		"SetFrustumLightCulling", &CCamera::SetFrustumLightCulling,
		"SetProjectionMode", &CCamera::SetProjectionMode
	);

	p_luaState.new_usertype<CLight>("Light",
		sol::base_classes, sol::bases<AComponent>(),
		"GetColor", &CLight::GetColor,
		"GetIntensity", &CLight::GetIntensity,
		"SetColor", &CLight::SetColor,
		"SetIntensity", &CLight::SetIntensity
	);

	p_luaState.new_usertype<CPointLight>("PointLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetConstant", &CPointLight::GetConstant,
		"GetLinear", &CPointLight::GetLinear,
		"GetQuadratic", &CPointLight::GetQuadratic,
		"SetConstant", &CPointLight::SetConstant,
		"SetLinear", &CPointLight::SetLinear,
		"SetQuadratic", &CPointLight::SetQuadratic
	);

	p_luaState.new_usertype<CSpotLight>("SpotLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetConstant", &CSpotLight::GetConstant,
		"GetLinear", &CSpotLight::GetLinear,
		"GetQuadratic", &CSpotLight::GetQuadratic,
		"GetCutOff", &CSpotLight::GetCutoff,
		"GetOuterCutOff", &CSpotLight::GetOuterCutoff,
		"SetConstant", &CSpotLight::SetConstant,
		"SetLinear", &CSpotLight::SetLinear,
		"SetQuadratic", &CSpotLight::SetQuadratic,
		"SetCutOff", &CSpotLight::SetCutoff,
		"SetOuterCutOff", &CSpotLight::SetOuterCutoff
	);

	p_luaState.new_usertype<CAmbientBoxLight>("AmbientBoxLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetSize", &CAmbientBoxLight::GetSize,
		"SetSize", &CAmbientBoxLight::SetSize
	);

	p_luaState.new_usertype<CAmbientSphereLight>("AmbientSphereLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetRadius", &CAmbientSphereLight::GetRadius,
		"SetRadius", &CAmbientSphereLight::SetRadius
	);

	p_luaState.new_usertype<CDirectionalLight>("DirectionalLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetCastShadow", &CDirectionalLight::GetCastShadows,
		"GetCastShadows", &CDirectionalLight::GetCastShadows,
		"SetCastShadow", &CDirectionalLight::SetCastShadows,
		"SetCastShadows", &CDirectionalLight::SetCastShadows,
		"GetShadowAreaSize", &CDirectionalLight::GetShadowAreaSize,
		"SetShadowAreaSize", &CDirectionalLight::SetShadowAreaSize,
		"GetShadowFollowCamera", &CDirectionalLight::GetShadowFollowCamera,
		"SetShadowFollowCamera", &CDirectionalLight::SetShadowFollowCamera,
		"GetShadowMapResolution", &CDirectionalLight::GetShadowMapResolution,
		"SetShadowMapResolution", &CDirectionalLight::SetShadowMapResolution
	);

	p_luaState.new_usertype<CAudioSource>("AudioSource",
		sol::base_classes, sol::bases<AComponent>(),
		"Play", &CAudioSource::Play,
		"Stop", &CAudioSource::Stop,
		"Pause", &CAudioSource::Pause,
		"Resume", &CAudioSource::Resume,
		"GetSound", &CAudioSource::GetSound,
		"GetVolume", &CAudioSource::GetVolume,
		"GetPan", &CAudioSource::GetPan,
		"IsLooped", &CAudioSource::IsLooped,
		"IsAutoplayed", &CAudioSource::IsAutoplayed,
		"GetPitch", &CAudioSource::GetPitch,
		"IsPlaying", &CAudioSource::IsPlaying,
		"IsSpatial", &CAudioSource::IsSpatial,
		"GetAttenuationThreshold", &CAudioSource::GetAttenuationThreshold,
		"SetSound", &CAudioSource::SetSound,
		"SetVolume", &CAudioSource::SetVolume,
		"SetPan", &CAudioSource::SetPan,
		"SetLooped", &CAudioSource::SetLooped,
		"SetAutoplay", &CAudioSource::SetAutoplay,
		"SetPitch", &CAudioSource::SetPitch,
		"SetSpatial", &CAudioSource::SetSpatial,
		"SetAttenuationThreshold", &CAudioSource::SetAttenuationThreshold
	);

	p_luaState.new_usertype<CAudioListener>("AudioListener",
		sol::base_classes, sol::bases<AComponent>()
	);

	p_luaState.new_usertype<OvCore::Rendering::PostProcess::EffectSettings>("EffectSettings",
		"Enabled", &OvCore::Rendering::PostProcess::EffectSettings::enabled
	);

	p_luaState.new_usertype<OvCore::Rendering::PostProcess::BloomSettings>("BloomSettings",
		sol::base_classes, sol::bases<OvCore::Rendering::PostProcess::EffectSettings>(),
		"Intensity", &OvCore::Rendering::PostProcess::BloomSettings::intensity,
		"Passes", &OvCore::Rendering::PostProcess::BloomSettings::passes
	);

	p_luaState.new_usertype<OvCore::Rendering::PostProcess::AutoExposureSettings>("AutoExposureSettings",
		sol::base_classes, sol::bases<OvCore::Rendering::PostProcess::EffectSettings>(),
		"CenterWeightBias", &OvCore::Rendering::PostProcess::AutoExposureSettings::centerWeightBias,
		"MinLuminanceEV", &OvCore::Rendering::PostProcess::AutoExposureSettings::minLuminanceEV,
		"MaxLuminanceEV", &OvCore::Rendering::PostProcess::AutoExposureSettings::maxLuminanceEV,
		"ExposureCompensationEV", &OvCore::Rendering::PostProcess::AutoExposureSettings::exposureCompensationEV,
		"Progressive", &OvCore::Rendering::PostProcess::AutoExposureSettings::progressive,
		"SpeedDown", &OvCore::Rendering::PostProcess::AutoExposureSettings::speedDown,
		"SpeedUp", &OvCore::Rendering::PostProcess::AutoExposureSettings::speedUp
	);

	p_luaState.new_enum<OvCore::Rendering::PostProcess::ETonemappingMode>("TonemappingMode", {
		{"NEUTRAL", OvCore::Rendering::PostProcess::ETonemappingMode::NEUTRAL},
		{"REINHARD", OvCore::Rendering::PostProcess::ETonemappingMode::REINHARD},
		{"REINHARD_JODIE", OvCore::Rendering::PostProcess::ETonemappingMode::REINHARD_JODIE},
		{"UNCHARTED2", OvCore::Rendering::PostProcess::ETonemappingMode::UNCHARTED2},
		{"UNCHARTED2_FILMIC", OvCore::Rendering::PostProcess::ETonemappingMode::UNCHARTED2_FILMIC},
		{"ACES", OvCore::Rendering::PostProcess::ETonemappingMode::ACES}
		});

	p_luaState.new_usertype<OvCore::Rendering::PostProcess::TonemappingSettings>("TonemappingSettings",
		sol::base_classes, sol::bases<OvCore::Rendering::PostProcess::EffectSettings>(),
		"Exposure", &OvCore::Rendering::PostProcess::TonemappingSettings::exposure,
		"Mode", &OvCore::Rendering::PostProcess::TonemappingSettings::mode,
		"GammaCorrection", &OvCore::Rendering::PostProcess::TonemappingSettings::gammaCorrection
	);

	p_luaState.new_usertype<OvCore::Rendering::PostProcess::FXAASettings>("FXAASettings",
		sol::base_classes, sol::bases<OvCore::Rendering::PostProcess::EffectSettings>()
	);

	// The settings getters are exposed as mutable references on purpose: the
	// C++ accessors return const&, but scripts are expected to tweak fields
	// in place (stack:GetBloomSettings().Intensity = 2.0). Handing sol a
	// const userdata would make those writes silently fail or error.
	p_luaState.new_usertype<CPostProcessStack>("PostProcessStack",
		sol::base_classes, sol::bases<AComponent>(),
		"GetTonemappingSettings", [](CPostProcessStack& p_this) -> OvCore::Rendering::PostProcess::TonemappingSettings& {
			return const_cast<OvCore::Rendering::PostProcess::TonemappingSettings&>(p_this.GetTonemappingSettings());
		},
		"GetBloomSettings", [](CPostProcessStack& p_this) -> OvCore::Rendering::PostProcess::BloomSettings& {
			return const_cast<OvCore::Rendering::PostProcess::BloomSettings&>(p_this.GetBloomSettings());
		},
		"GetAutoExposureSettings", [](CPostProcessStack& p_this) -> OvCore::Rendering::PostProcess::AutoExposureSettings& {
			return const_cast<OvCore::Rendering::PostProcess::AutoExposureSettings&>(p_this.GetAutoExposureSettings());
		},
		"GetFXAASettings", [](CPostProcessStack& p_this) -> OvCore::Rendering::PostProcess::FXAASettings& {
			return const_cast<OvCore::Rendering::PostProcess::FXAASettings&>(p_this.GetFXAASettings());
		},
		"SetTonemappingSettings", &CPostProcessStack::SetTonemappingSettings,
		"SetBloomSettings", &CPostProcessStack::SetBloomSettings,
		"SetAutoExposureSettings", &CPostProcessStack::SetAutoExposureSettings,
		"SetFXAASettings", &CPostProcessStack::SetFXAASettings
	);

	p_luaState.new_enum<CReflectionProbe::ERefreshMode>("ReflectionProbeRefreshMode", {
		{ "REALTIME", CReflectionProbe::ERefreshMode::REALTIME },
		{ "ONCE", CReflectionProbe::ERefreshMode::ONCE },
		{ "ON_DEMAND", CReflectionProbe::ERefreshMode::ON_DEMAND }
	});

	p_luaState.new_enum<CReflectionProbe::ECaptureSpeed>("ReflectionProbeCaptureSpeed", {
		{ "ONE_FACE", CReflectionProbe::ECaptureSpeed::ONE_FACE },
		{ "TWO_FACES", CReflectionProbe::ECaptureSpeed::TWO_FACES },
		{ "THREE_FACES", CReflectionProbe::ECaptureSpeed::THREE_FACES },
		{ "SIX_FACES", CReflectionProbe::ECaptureSpeed::SIX_FACES }
	});

	p_luaState.new_enum<CReflectionProbe::EInfluencePolicy>("ReflectionProbeInfluencePolicy", {
		{ "GLOBAL", CReflectionProbe::EInfluencePolicy::GLOBAL },
		{ "LOCAL", CReflectionProbe::EInfluencePolicy::LOCAL }
	});

	// Add bindings for the new CReflectionProbe component
	p_luaState.new_usertype<CReflectionProbe>("ReflectionProbe",
		sol::base_classes, sol::bases<AComponent>(),
		"SetRefreshMode", &CReflectionProbe::SetRefreshMode,
		"GetRefreshMode", &CReflectionProbe::GetRefreshMode,
		"SetCaptureSpeed", &CReflectionProbe::SetCaptureSpeed,
		"GetCaptureSpeed", &CReflectionProbe::GetCaptureSpeed,
		"SetCubemapResolution", &CReflectionProbe::SetCubemapResolution,
		"GetCubemapResolution", &CReflectionProbe::GetCubemapResolution,
		"SetCapturePosition", &CReflectionProbe::SetCapturePosition,
		"GetCapturePosition", &CReflectionProbe::GetCapturePosition,
		"SetInfluencePolicy", &CReflectionProbe::SetInfluencePolicy,
		"GetInfluencePolicy", &CReflectionProbe::GetInfluencePolicy,
		"SetInfluenceSize", &CReflectionProbe::SetInfluenceSize,
		"GetInfluenceSize", &CReflectionProbe::GetInfluenceSize,
		"SetBoxProjection", &CReflectionProbe::SetBoxProjection,
		"IsBoxProjectionEnabled", &CReflectionProbe::IsBoxProjectionEnabled,
		"GetBrightness", &CReflectionProbe::GetBrightness,
		"SetBrightness", &CReflectionProbe::SetBrightness,
		"RequestCapture", &CReflectionProbe::RequestCapture,
		"GetCubemap", &CReflectionProbe::GetCubemap
	);
}
