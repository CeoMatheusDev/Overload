/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <optional>
#include <string>

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/AComponent.h>
#include <OvCore/ECS/Components/CAmbientBoxLight.h>
#include <OvCore/ECS/Components/CAmbientSphereLight.h>
#include <OvCore/ECS/Components/CAudioListener.h>
#include <OvCore/ECS/Components/CAudioSource.h>
#include <OvCore/ECS/Components/CCamera.h>
#include <OvCore/ECS/Components/CDirectionalLight.h>
#include <OvCore/ECS/Components/CLight.h>
#include <OvCore/ECS/Components/CMaterialRenderer.h>
#include <OvCore/ECS/Components/CModelRenderer.h>
#include <OvCore/ECS/Components/CPhysicalBox.h>
#include <OvCore/ECS/Components/CPhysicalCapsule.h>
#include <OvCore/ECS/Components/CPhysicalObject.h>
#include <OvCore/ECS/Components/CPhysicalSphere.h>
#include <OvCore/ECS/Components/CPointLight.h>
#include <OvCore/ECS/Components/CPostProcessStack.h>
#include <OvCore/ECS/Components/CReflectionProbe.h>
#include <OvCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <OvCore/ECS/Components/CSpotLight.h>
#include <OvCore/ECS/Components/CTransform.h>
#include <OvCore/Scripting/Lua/LuauBinding.h>

void BindLuaComponents(lua_State* p_luaState)
{
	using namespace OvMaths;
	using namespace OvCore::ECS;
	using namespace OvCore::ECS::Components;
	using OvCore::Scripting::Luau::Class;
	using OvCore::Scripting::Luau::Overload;
	using OvCore::Scripting::Luau::RegisterEnum;
	using OvCore::Scripting::Luau::TypeName;

	Class<AComponent>(p_luaState, "Component")
		.Method("GetOwner", [](AComponent& p_component) -> Actor& { return p_component.owner; });

	Class<CTransform>(p_luaState, "Transform", TypeName<AComponent>())
		.Method("SetPosition", &CTransform::SetLocalPosition)
		.Method("SetRotation", &CTransform::SetLocalRotation)
		.Method("SetScale", &CTransform::SetLocalScale)
		.Method("SetLocalPosition", &CTransform::SetLocalPosition)
		.Method("SetLocalRotation", &CTransform::SetLocalRotation)
		.Method("SetLocalScale", &CTransform::SetLocalScale)
		.Method("SetWorldPosition", &CTransform::SetWorldPosition)
		.Method("SetWorldRotation", &CTransform::SetWorldRotation)
		.Method("SetWorldScale", &CTransform::SetWorldScale)
		.Method("GetPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldPosition(); })
		.Method("GetRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetWorldRotation(); })
		.Method("GetScale", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldScale(); })
		.Method("GetLocalPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetLocalPosition(); })
		.Method("GetLocalRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetLocalRotation(); })
		.Method("GetLocalScale", [](CTransform& p_this) -> FVector3 { return p_this.GetLocalScale(); })
		.Method("GetWorldPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldPosition(); })
		.Method("GetWorldRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetWorldRotation(); })
		.Method("GetWorldScale", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldScale(); })
		.Method("GetForward", &CTransform::GetWorldForward)
		.Method("GetUp", &CTransform::GetWorldUp)
		.Method("GetRight", &CTransform::GetWorldRight)
		.Method("GetLocalForward", &CTransform::GetLocalForward)
		.Method("GetLocalUp", &CTransform::GetLocalUp)
		.Method("GetLocalRight", &CTransform::GetLocalRight)
		.Method("GetWorldForward", &CTransform::GetWorldForward)
		.Method("GetWorldUp", &CTransform::GetWorldUp)
		.Method("GetWorldRight", &CTransform::GetWorldRight);

	RegisterEnum<CModelRenderer::EFrustumBehaviour>(p_luaState, "FrustumBehaviour", {
		{ "DISABLED", CModelRenderer::EFrustumBehaviour::DISABLED },
		{ "MESH_BOUNDS", CModelRenderer::EFrustumBehaviour::MESH_BOUNDS },
		{ "CUSTOM_BOUNDS", CModelRenderer::EFrustumBehaviour::CUSTOM_BOUNDS }
	});

	Class<CModelRenderer>(p_luaState, "ModelRenderer", TypeName<AComponent>())
		.Method("GetModel", &CModelRenderer::GetModel)
		.Method("SetModel", [](CModelRenderer& p_this, OvRendering::Resources::Model* p_model) {
			p_this.SetModel(p_model);
		})
		.Method("GetFrustumBehaviour", &CModelRenderer::GetFrustumBehaviour)
		.Method("SetFrustumBehaviour", &CModelRenderer::SetFrustumBehaviour);

	Class<CMaterialRenderer>(p_luaState, "MaterialRenderer", TypeName<AComponent>())
		.Method("SetMaterial", &CMaterialRenderer::SetMaterialAtIndex)
		.Method("SetUserMatrixElement", &CMaterialRenderer::SetUserMatrixElement)
		.Method("GetUserMatrixElement", &CMaterialRenderer::GetUserMatrixElement);

	Class<CSkinnedMeshRenderer>(p_luaState, "SkinnedMeshRenderer", TypeName<AComponent>())
		.Method("GetLayerCount", &CSkinnedMeshRenderer::GetLayerCount)
		.Method("AddLayer", &CSkinnedMeshRenderer::AddLayer)
		.Method("RemoveLayer", &CSkinnedMeshRenderer::RemoveLayer)
		.Method("Play", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Play(p_layer.value_or(0)); })
		.Method("Pause", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Pause(p_layer.value_or(0)); })
		.Method("Stop", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Stop(p_layer.value_or(0)); })
		.Method("IsPlaying", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsPlaying(p_layer.value_or(0)); })
		.Method("SetLooping", [](CSkinnedMeshRenderer& p_this, bool p_value, std::optional<uint32_t> p_layer) { p_this.SetLooping(p_value, p_layer.value_or(0)); })
		.Method("IsLooping", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsLooping(p_layer.value_or(0)); })
		.Method("SetPlaybackSpeed", [](CSkinnedMeshRenderer& p_this, float p_value, std::optional<uint32_t> p_layer) { p_this.SetPlaybackSpeed(p_value, p_layer.value_or(0)); })
		.Method("GetPlaybackSpeed", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetPlaybackSpeed(p_layer.value_or(0)); })
		.Method("SetLayerWeight", [](CSkinnedMeshRenderer& p_this, float p_value, std::optional<uint32_t> p_layer) { p_this.SetLayerWeight(p_value, p_layer.value_or(0)); })
		.Method("GetLayerWeight", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetLayerWeight(p_layer.value_or(0)); })
		.Method("SetMeshBoundsScale", &CSkinnedMeshRenderer::SetMeshBoundsScale)
		.Method("GetMeshBoundsScale", &CSkinnedMeshRenderer::GetMeshBoundsScale)
		.Method("SetTime", [](CSkinnedMeshRenderer& p_this, float p_timeSeconds, std::optional<uint32_t> p_layer) { p_this.SetTime(p_timeSeconds, p_layer.value_or(0)); })
		.Method("GetTime", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetTime(p_layer.value_or(0)); })
		.Method("SetAnimationSourceModel", [](CSkinnedMeshRenderer& p_this, OvRendering::Resources::Model* p_model, std::optional<uint32_t> p_layer) { p_this.SetAnimationSourceModel(p_model, p_layer.value_or(0)); })
		.Method("GetAnimationSourceModel", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetAnimationSourceModel(p_layer.value_or(0)); })
		.Method("IsAnimationSourceCompatible", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsAnimationSourceCompatible(p_layer.value_or(0)); })
		.Method("GetAnimationCount", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetAnimationCount(p_layer.value_or(0)); })
		.Method("GetAnimationName", [](CSkinnedMeshRenderer& p_this, uint32_t p_index, std::optional<uint32_t> p_layer) { return p_this.GetAnimationName(p_index, p_layer.value_or(0)); })
		.Method("SetAnimation", Overload(
			[](CSkinnedMeshRenderer& p_this, const std::string& p_name, std::optional<uint32_t> p_layer)
			{
				return p_this.SetAnimation(p_name, p_layer.value_or(0));
			},
			[](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_index, std::optional<uint32_t> p_layer)
			{
				return p_this.SetAnimation(p_index, p_layer.value_or(0));
			}))
		.Method("GetActiveAnimationIndex", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetActiveAnimationIndex(p_layer.value_or(0)); })
		.Method("GetActiveAnimationName", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetActiveAnimationName(p_layer.value_or(0)); })
		.Method("GetBoneCount", &CSkinnedMeshRenderer::GetBoneCount)
		.Method("GetBoneName", &CSkinnedMeshRenderer::GetBoneName)
		.Method("GetBoneIndex", &CSkinnedMeshRenderer::GetBoneIndex)
		.Method("GetBoneLocalPosition", &CSkinnedMeshRenderer::GetBoneLocalPosition)
		.Method("GetBoneLocalRotation", &CSkinnedMeshRenderer::GetBoneLocalRotation)
		.Method("GetBoneLocalScale", &CSkinnedMeshRenderer::GetBoneLocalScale)
		.Method("GetBoneGlobalPosition", &CSkinnedMeshRenderer::GetBoneGlobalPosition)
		.Method("GetBoneGlobalRotation", &CSkinnedMeshRenderer::GetBoneGlobalRotation)
		.Method("GetBoneGlobalScale", &CSkinnedMeshRenderer::GetBoneGlobalScale)
		.Method("SetBoneLocalPosition", &CSkinnedMeshRenderer::SetBoneLocalPosition)
		.Method("SetBoneLocalRotation", &CSkinnedMeshRenderer::SetBoneLocalRotation)
		.Method("SetBoneLocalScale", &CSkinnedMeshRenderer::SetBoneLocalScale);

	RegisterEnum<OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode>(p_luaState, "CollisionDetectionMode", {
		{ "DISCRETE", OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode::DISCRETE },
		{ "CONTINUOUS", OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode::CONTINUOUS }
	});

	Class<CPhysicalObject>(p_luaState, "PhysicalObject", TypeName<AComponent>())
		.Method("GetMass", &CPhysicalObject::GetMass)
		.Method("SetMass", &CPhysicalObject::SetMass)
		.Method("GetFriction", &CPhysicalObject::GetFriction)
		.Method("SetFriction", &CPhysicalObject::SetFriction)
		.Method("GetBounciness", &CPhysicalObject::GetBounciness)
		.Method("SetBounciness", &CPhysicalObject::SetBounciness)
		.Method("SetLinearVelocity", &CPhysicalObject::SetLinearVelocity)
		.Method("SetAngularVelocity", &CPhysicalObject::SetAngularVelocity)
		.Method("GetLinearVelocity", &CPhysicalObject::GetLinearVelocity)
		.Method("GetAngularVelocity", &CPhysicalObject::GetAngularVelocity)
		.Method("SetLinearFactor", &CPhysicalObject::SetLinearFactor)
		.Method("SetAngularFactor", &CPhysicalObject::SetAngularFactor)
		.Method("GetLinearFactor", &CPhysicalObject::GetLinearFactor)
		.Method("GetAngularFactor", &CPhysicalObject::GetAngularFactor)
		.Method("IsTrigger", &CPhysicalObject::IsTrigger)
		.Method("SetTrigger", &CPhysicalObject::SetTrigger)
		.Method("AddForce", &CPhysicalObject::AddForce)
		.Method("AddImpulse", &CPhysicalObject::AddImpulse)
		.Method("ClearForces", &CPhysicalObject::ClearForces)
		.Method("SetCollisionDetectionMode", &CPhysicalObject::SetCollisionDetectionMode)
		.Method("GetCollisionMode", &CPhysicalObject::GetCollisionDetectionMode)
		.Method("SetKinematic", &CPhysicalObject::SetKinematic);

	Class<CPhysicalBox>(p_luaState, "PhysicalBox", TypeName<CPhysicalObject>())
		.Method("GetSize", &CPhysicalBox::GetSize)
		.Method("SetSize", &CPhysicalBox::SetSize);

	Class<CPhysicalSphere>(p_luaState, "PhysicalSphere", TypeName<CPhysicalObject>())
		.Method("GetRadius", &CPhysicalSphere::GetRadius)
		.Method("SetRadius", &CPhysicalSphere::SetRadius);

	Class<CPhysicalCapsule>(p_luaState, "PhysicalCapsule", TypeName<CPhysicalObject>())
		.Method("GetRadius", &CPhysicalCapsule::GetRadius)
		.Method("SetRadius", &CPhysicalCapsule::SetRadius)
		.Method("GetHeight", &CPhysicalCapsule::GetHeight)
		.Method("SetHeight", &CPhysicalCapsule::SetHeight);

	RegisterEnum<OvRendering::Settings::EProjectionMode>(p_luaState, "ProjectionMode", {
		{ "ORTHOGRAPHIC", OvRendering::Settings::EProjectionMode::ORTHOGRAPHIC },
		{ "PERSPECTIVE", OvRendering::Settings::EProjectionMode::PERSPECTIVE }
	});

	Class<CCamera>(p_luaState, "Camera", TypeName<AComponent>())
		.Method("GetFov", &CCamera::GetFov)
		.Method("GetSize", &CCamera::GetSize)
		.Method("GetNear", &CCamera::GetNear)
		.Method("GetFar", &CCamera::GetFar)
		.Method("GetClearColor", &CCamera::GetClearColor)
		.Method("SetFov", &CCamera::SetFov)
		.Method("SetSize", &CCamera::SetSize)
		.Method("SetNear", &CCamera::SetNear)
		.Method("SetFar", &CCamera::SetFar)
		.Method("SetClearColor", &CCamera::SetClearColor)
		.Method("HasFrustumGeometryCulling", &CCamera::HasFrustumGeometryCulling)
		.Method("HasFrustumLightCulling", &CCamera::HasFrustumLightCulling)
		.Method("GetProjectionMode", &CCamera::GetProjectionMode)
		.Method("SetFrustumGeometryCulling", &CCamera::SetFrustumGeometryCulling)
		.Method("SetFrustumLightCulling", &CCamera::SetFrustumLightCulling)
		.Method("SetProjectionMode", &CCamera::SetProjectionMode);

	Class<CLight>(p_luaState, "Light", TypeName<AComponent>())
		.Method("GetColor", &CLight::GetColor)
		.Method("GetIntensity", &CLight::GetIntensity)
		.Method("SetColor", &CLight::SetColor)
		.Method("SetIntensity", &CLight::SetIntensity);

	Class<CPointLight>(p_luaState, "PointLight", TypeName<CLight>())
		.Method("GetConstant", &CPointLight::GetConstant)
		.Method("GetLinear", &CPointLight::GetLinear)
		.Method("GetQuadratic", &CPointLight::GetQuadratic)
		.Method("SetConstant", &CPointLight::SetConstant)
		.Method("SetLinear", &CPointLight::SetLinear)
		.Method("SetQuadratic", &CPointLight::SetQuadratic);

	Class<CSpotLight>(p_luaState, "SpotLight", TypeName<CLight>())
		.Method("GetConstant", &CSpotLight::GetConstant)
		.Method("GetLinear", &CSpotLight::GetLinear)
		.Method("GetQuadratic", &CSpotLight::GetQuadratic)
		.Method("GetCutOff", &CSpotLight::GetCutoff)
		.Method("GetOuterCutOff", &CSpotLight::GetOuterCutoff)
		.Method("SetConstant", &CSpotLight::SetConstant)
		.Method("SetLinear", &CSpotLight::SetLinear)
		.Method("SetQuadratic", &CSpotLight::SetQuadratic)
		.Method("SetCutOff", &CSpotLight::SetCutoff)
		.Method("SetOuterCutOff", &CSpotLight::SetOuterCutoff);

	Class<CAmbientBoxLight>(p_luaState, "AmbientBoxLight", TypeName<CLight>())
		.Method("GetSize", &CAmbientBoxLight::GetSize)
		.Method("SetSize", &CAmbientBoxLight::SetSize);

	Class<CAmbientSphereLight>(p_luaState, "AmbientSphereLight", TypeName<CLight>())
		.Method("GetRadius", &CAmbientSphereLight::GetRadius)
		.Method("SetRadius", &CAmbientSphereLight::SetRadius);

	Class<CDirectionalLight>(p_luaState, "DirectionalLight", TypeName<CLight>())
		.Method("GetCastShadow", &CDirectionalLight::GetCastShadows)
		.Method("SetCastShadow", &CDirectionalLight::SetCastShadows)
		.Method("GetShadowAreaSize", &CDirectionalLight::GetShadowAreaSize)
		.Method("SetShadowAreaSize", &CDirectionalLight::SetShadowAreaSize)
		.Method("GetShadowFollowCamera", &CDirectionalLight::GetShadowFollowCamera)
		.Method("SetShadowFollowCamera", &CDirectionalLight::SetShadowFollowCamera)
		.Method("GetShadowMapResolution", &CDirectionalLight::GetShadowMapResolution)
		.Method("SetShadowMapResolution", &CDirectionalLight::SetShadowMapResolution);

	Class<CAudioSource>(p_luaState, "AudioSource", TypeName<AComponent>())
		.Method("Play", &CAudioSource::Play)
		.Method("Stop", &CAudioSource::Stop)
		.Method("Pause", &CAudioSource::Pause)
		.Method("Resume", &CAudioSource::Resume)
		.Method("GetSound", &CAudioSource::GetSound)
		.Method("GetVolume", &CAudioSource::GetVolume)
		.Method("GetPan", &CAudioSource::GetPan)
		.Method("IsLooped", &CAudioSource::IsLooped)
		.Method("GetPitch", &CAudioSource::GetPitch)
		.Method("IsPlaying", &CAudioSource::IsPlaying)
		.Method("IsSpatial", &CAudioSource::IsSpatial)
		.Method("GetAttenuationThreshold", &CAudioSource::GetAttenuationThreshold)
		.Method("SetSound", &CAudioSource::SetSound)
		.Method("SetVolume", &CAudioSource::SetVolume)
		.Method("SetPan", &CAudioSource::SetPan)
		.Method("SetLooped", &CAudioSource::SetLooped)
		.Method("SetPitch", &CAudioSource::SetPitch)
		.Method("SetSpatial", &CAudioSource::SetSpatial)
		.Method("SetAttenuationThreshold", &CAudioSource::SetAttenuationThreshold);

	Class<CAudioListener>(p_luaState, "AudioListener", TypeName<AComponent>());

	using namespace OvCore::Rendering::PostProcess;

	Class<EffectSettings>(p_luaState, "EffectSettings")
		.Field("Enabled", &EffectSettings::enabled);

	Class<BloomSettings>(p_luaState, "BloomSettings", TypeName<EffectSettings>())
		.Field("Intensity", &BloomSettings::intensity)
		.Field("Passes", &BloomSettings::passes);

	Class<AutoExposureSettings>(p_luaState, "AutoExposureSettings", TypeName<EffectSettings>())
		.Field("CenterWeightBias", &AutoExposureSettings::centerWeightBias)
		.Field("MinLuminanceEV", &AutoExposureSettings::minLuminanceEV)
		.Field("MaxLuminanceEV", &AutoExposureSettings::maxLuminanceEV)
		.Field("ExposureCompensationEV", &AutoExposureSettings::exposureCompensationEV)
		.Field("Progressive", &AutoExposureSettings::progressive)
		.Field("SpeedDown", &AutoExposureSettings::speedDown)
		.Field("SpeedUp", &AutoExposureSettings::speedUp);

	RegisterEnum<ETonemappingMode>(p_luaState, "TonemappingMode", {
		{ "NEUTRAL", ETonemappingMode::NEUTRAL },
		{ "REINHARD", ETonemappingMode::REINHARD },
		{ "REINHARD_JODIE", ETonemappingMode::REINHARD_JODIE },
		{ "UNCHARTED2", ETonemappingMode::UNCHARTED2 },
		{ "UNCHARTED2_FILMIC", ETonemappingMode::UNCHARTED2_FILMIC },
		{ "ACES", ETonemappingMode::ACES }
	});

	Class<TonemappingSettings>(p_luaState, "TonemappingSettings", TypeName<EffectSettings>())
		.Field("Exposure", &TonemappingSettings::exposure)
		.Field("Mode", &TonemappingSettings::mode)
		.Field("GammaCorrection", &TonemappingSettings::gammaCorrection);

	Class<FXAASettings>(p_luaState, "FXAASettings", TypeName<EffectSettings>());

	Class<CPostProcessStack>(p_luaState, "PostProcessStack", TypeName<AComponent>())
		.Method("GetTonemappingSettings", &CPostProcessStack::GetTonemappingSettings)
		.Method("GetBloomSettings", &CPostProcessStack::GetBloomSettings)
		.Method("GetAutoExposureSettings", &CPostProcessStack::GetAutoExposureSettings)
		.Method("GetFXAASettings", &CPostProcessStack::GetFXAASettings)
		.Method("SetTonemappingSettings", &CPostProcessStack::SetTonemappingSettings)
		.Method("SetBloomSettings", &CPostProcessStack::SetBloomSettings)
		.Method("SetAutoExposureSettings", &CPostProcessStack::SetAutoExposureSettings)
		.Method("SetFXAASettings", &CPostProcessStack::SetFXAASettings);

	RegisterEnum<CReflectionProbe::ERefreshMode>(p_luaState, "ReflectionProbeRefreshMode", {
		{ "REALTIME", CReflectionProbe::ERefreshMode::REALTIME },
		{ "ONCE", CReflectionProbe::ERefreshMode::ONCE },
		{ "ON_DEMAND", CReflectionProbe::ERefreshMode::ON_DEMAND }
	});

	RegisterEnum<CReflectionProbe::ECaptureSpeed>(p_luaState, "ReflectionProbeCaptureSpeed", {
		{ "ONE_FACE", CReflectionProbe::ECaptureSpeed::ONE_FACE },
		{ "TWO_FACES", CReflectionProbe::ECaptureSpeed::TWO_FACES },
		{ "THREE_FACES", CReflectionProbe::ECaptureSpeed::THREE_FACES },
		{ "SIX_FACES", CReflectionProbe::ECaptureSpeed::SIX_FACES }
	});

	RegisterEnum<CReflectionProbe::EInfluencePolicy>(p_luaState, "ReflectionProbeInfluencePolicy", {
		{ "GLOBAL", CReflectionProbe::EInfluencePolicy::GLOBAL },
		{ "LOCAL", CReflectionProbe::EInfluencePolicy::LOCAL }
	});

	Class<CReflectionProbe>(p_luaState, "ReflectionProbe", TypeName<AComponent>())
		.Method("SetRefreshMode", &CReflectionProbe::SetRefreshMode)
		.Method("GetRefreshMode", &CReflectionProbe::GetRefreshMode)
		.Method("SetCaptureSpeed", &CReflectionProbe::SetCaptureSpeed)
		.Method("GetCaptureSpeed", &CReflectionProbe::GetCaptureSpeed)
		.Method("SetCubemapResolution", &CReflectionProbe::SetCubemapResolution)
		.Method("GetCubemapResolution", &CReflectionProbe::GetCubemapResolution)
		.Method("SetCapturePosition", &CReflectionProbe::SetCapturePosition)
		.Method("GetCapturePosition", &CReflectionProbe::GetCapturePosition)
		.Method("SetInfluencePolicy", &CReflectionProbe::SetInfluencePolicy)
		.Method("GetInfluencePolicy", &CReflectionProbe::GetInfluencePolicy)
		.Method("SetInfluenceSize", &CReflectionProbe::SetInfluenceSize)
		.Method("GetInfluenceSize", &CReflectionProbe::GetInfluenceSize)
		.Method("SetBoxProjection", &CReflectionProbe::SetBoxProjection)
		.Method("IsBoxProjectionEnabled", &CReflectionProbe::IsBoxProjectionEnabled)
		.Method("RequestCapture", &CReflectionProbe::RequestCapture)
		.Method("GetCubemap", &CReflectionProbe::GetCubemap);
}
