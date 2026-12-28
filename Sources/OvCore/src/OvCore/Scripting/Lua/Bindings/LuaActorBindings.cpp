/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <filesystem>
#include <format>

#include <sol/sol.hpp>

#include <OvCore/ECS/Actor.h>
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
#include <OvCore/Scripting/Lua/LuaScriptEngine.h>

namespace
{
	using namespace OvCore::ECS;
	using namespace OvCore::ECS::Components;

	// Resolves a behaviour (by script stem name, exact name, or name without
	// extension) to its Lua script table, or nil when there is no match or
	// the script failed to load.
	sol::table FindBehaviourTable(Actor& p_actor, const std::string& p_name)
	{
		// First try matching by script name (stem without path or extension)
		Behaviour* behaviour = nullptr;
		for (auto& [key, b] : p_actor.GetBehaviours())
		{
			if (std::filesystem::path(b.name).stem().string() == p_name)
			{
				behaviour = &b;
				break;
			}
		}

		// Fall back to path-based match: try as-is, then with .lua appended if no extension given
		if (!behaviour)
		{
			behaviour = p_actor.GetBehaviour(p_name);
		}

		if (!behaviour && std::filesystem::path(p_name).extension().empty())
		{
			behaviour = p_actor.GetBehaviour(p_name + ".lua");
		}

		if (behaviour)
		{
			if (auto script = behaviour->GetScript())
			{
				return *static_cast<OvCore::Scripting::LuaScript&>(script.value()).GetContext().table;
			}
		}
		return sol::nil;
	}

	template<typename T>
	sol::object GetComponentObject(lua_State* p_luaState, Actor& p_actor)
	{
		T* component = p_actor.GetComponent<T>();
		return component ? sol::make_object(p_luaState, component) : sol::make_object(p_luaState, sol::nil);
	}

	template<typename T>
	bool HasComponentOfType(Actor& p_actor)
	{
		return p_actor.GetComponent<T>() != nullptr;
	}

	template<typename T>
	bool RemoveComponentOfType(Actor& p_actor)
	{
		return p_actor.RemoveComponent<T>();
	}

	// Generic component access by (Lua) type name, for data-driven scripts:
	// actor:GetComponentByName("PhysicalBox"), actor:HasComponent("Camera"),
	// actor:RemoveComponent("PointLight"). "Transform" is intentionally not
	// removable: every actor owns one by construction.
	sol::object GetComponentByName(lua_State* p_luaState, Actor& p_actor, const std::string& p_name)
	{
		if (p_name == "Transform") return GetComponentObject<CTransform>(p_luaState, p_actor);
		if (p_name == "ModelRenderer") return GetComponentObject<CModelRenderer>(p_luaState, p_actor);
		if (p_name == "MaterialRenderer") return GetComponentObject<CMaterialRenderer>(p_luaState, p_actor);
		if (p_name == "SkinnedMeshRenderer") return GetComponentObject<CSkinnedMeshRenderer>(p_luaState, p_actor);
		if (p_name == "Camera") return GetComponentObject<CCamera>(p_luaState, p_actor);
		if (p_name == "Light") return GetComponentObject<CLight>(p_luaState, p_actor);
		if (p_name == "PointLight") return GetComponentObject<CPointLight>(p_luaState, p_actor);
		if (p_name == "SpotLight") return GetComponentObject<CSpotLight>(p_luaState, p_actor);
		if (p_name == "DirectionalLight") return GetComponentObject<CDirectionalLight>(p_luaState, p_actor);
		if (p_name == "AmbientBoxLight") return GetComponentObject<CAmbientBoxLight>(p_luaState, p_actor);
		if (p_name == "AmbientSphereLight") return GetComponentObject<CAmbientSphereLight>(p_luaState, p_actor);
		if (p_name == "PhysicalObject") return GetComponentObject<CPhysicalObject>(p_luaState, p_actor);
		if (p_name == "PhysicalBox") return GetComponentObject<CPhysicalBox>(p_luaState, p_actor);
		if (p_name == "PhysicalSphere") return GetComponentObject<CPhysicalSphere>(p_luaState, p_actor);
		if (p_name == "PhysicalCapsule") return GetComponentObject<CPhysicalCapsule>(p_luaState, p_actor);
		if (p_name == "PhysicalCylinder") return GetComponentObject<CPhysicalCylinder>(p_luaState, p_actor);
		if (p_name == "PhysicalPlane") return GetComponentObject<CPhysicalPlane>(p_luaState, p_actor);
		if (p_name == "AudioSource") return GetComponentObject<CAudioSource>(p_luaState, p_actor);
		if (p_name == "AudioListener") return GetComponentObject<CAudioListener>(p_luaState, p_actor);
		if (p_name == "PostProcessStack") return GetComponentObject<CPostProcessStack>(p_luaState, p_actor);
		if (p_name == "ReflectionProbe") return GetComponentObject<CReflectionProbe>(p_luaState, p_actor);
		return sol::make_object(p_luaState, sol::nil);
	}

	bool HasComponentByName(Actor& p_actor, const std::string& p_name)
	{
		if (p_name == "Transform") return HasComponentOfType<CTransform>(p_actor);
		if (p_name == "ModelRenderer") return HasComponentOfType<CModelRenderer>(p_actor);
		if (p_name == "MaterialRenderer") return HasComponentOfType<CMaterialRenderer>(p_actor);
		if (p_name == "SkinnedMeshRenderer") return HasComponentOfType<CSkinnedMeshRenderer>(p_actor);
		if (p_name == "Camera") return HasComponentOfType<CCamera>(p_actor);
		if (p_name == "Light") return HasComponentOfType<CLight>(p_actor);
		if (p_name == "PointLight") return HasComponentOfType<CPointLight>(p_actor);
		if (p_name == "SpotLight") return HasComponentOfType<CSpotLight>(p_actor);
		if (p_name == "DirectionalLight") return HasComponentOfType<CDirectionalLight>(p_actor);
		if (p_name == "AmbientBoxLight") return HasComponentOfType<CAmbientBoxLight>(p_actor);
		if (p_name == "AmbientSphereLight") return HasComponentOfType<CAmbientSphereLight>(p_actor);
		if (p_name == "PhysicalObject") return HasComponentOfType<CPhysicalObject>(p_actor);
		if (p_name == "PhysicalBox") return HasComponentOfType<CPhysicalBox>(p_actor);
		if (p_name == "PhysicalSphere") return HasComponentOfType<CPhysicalSphere>(p_actor);
		if (p_name == "PhysicalCapsule") return HasComponentOfType<CPhysicalCapsule>(p_actor);
		if (p_name == "PhysicalCylinder") return HasComponentOfType<CPhysicalCylinder>(p_actor);
		if (p_name == "PhysicalPlane") return HasComponentOfType<CPhysicalPlane>(p_actor);
		if (p_name == "AudioSource") return HasComponentOfType<CAudioSource>(p_actor);
		if (p_name == "AudioListener") return HasComponentOfType<CAudioListener>(p_actor);
		if (p_name == "PostProcessStack") return HasComponentOfType<CPostProcessStack>(p_actor);
		if (p_name == "ReflectionProbe") return HasComponentOfType<CReflectionProbe>(p_actor);
		return false;
	}

	bool RemoveComponentByName(Actor& p_actor, const std::string& p_name)
	{
		if (p_name == "ModelRenderer") return RemoveComponentOfType<CModelRenderer>(p_actor);
		if (p_name == "MaterialRenderer") return RemoveComponentOfType<CMaterialRenderer>(p_actor);
		if (p_name == "SkinnedMeshRenderer") return RemoveComponentOfType<CSkinnedMeshRenderer>(p_actor);
		if (p_name == "Camera") return RemoveComponentOfType<CCamera>(p_actor);
		if (p_name == "PointLight") return RemoveComponentOfType<CPointLight>(p_actor);
		if (p_name == "SpotLight") return RemoveComponentOfType<CSpotLight>(p_actor);
		if (p_name == "DirectionalLight") return RemoveComponentOfType<CDirectionalLight>(p_actor);
		if (p_name == "AmbientBoxLight") return RemoveComponentOfType<CAmbientBoxLight>(p_actor);
		if (p_name == "AmbientSphereLight") return RemoveComponentOfType<CAmbientSphereLight>(p_actor);
		if (p_name == "PhysicalBox") return RemoveComponentOfType<CPhysicalBox>(p_actor);
		if (p_name == "PhysicalSphere") return RemoveComponentOfType<CPhysicalSphere>(p_actor);
		if (p_name == "PhysicalCapsule") return RemoveComponentOfType<CPhysicalCapsule>(p_actor);
		if (p_name == "PhysicalCylinder") return RemoveComponentOfType<CPhysicalCylinder>(p_actor);
		if (p_name == "PhysicalPlane") return RemoveComponentOfType<CPhysicalPlane>(p_actor);
		if (p_name == "AudioSource") return RemoveComponentOfType<CAudioSource>(p_actor);
		if (p_name == "AudioListener") return RemoveComponentOfType<CAudioListener>(p_actor);
		if (p_name == "PostProcessStack") return RemoveComponentOfType<CPostProcessStack>(p_actor);
		if (p_name == "ReflectionProbe") return RemoveComponentOfType<CReflectionProbe>(p_actor);
		return false;
	}
}

void BindLuaActor(sol::state& p_luaState)
{
	using namespace OvCore::ECS;
	using namespace OvCore::ECS::Components;

	p_luaState.new_usertype<Actor>("Actor",
		/* Methods */
		"GetName", &Actor::GetName,
		"SetName", &Actor::SetName,
		"GetTag", &Actor::GetTag,
		"GetChildren", &Actor::GetChildren,
		"FindChild", sol::overload(
			sol::resolve<Actor*(const std::string&, bool) const>(&Actor::FindChild),
			[](Actor& p_actor, const std::string& p_name) { return p_actor.FindChild(p_name, true); }
		),
		"SetTag", &Actor::SetTag,
		"GetID", &Actor::GetID,
		"GetGUID", [](Actor& p_actor) { return std::format("{:016X}", p_actor.GetGUID()); },
		"GetParent", &Actor::GetParent,
		"SetParent", &Actor::SetParent,
		"DetachFromParent", &Actor::DetachFromParent,
		"HasParent", &Actor::HasParent,
		"Destroy", &Actor::MarkAsDestroy,
		"IsAlive", &Actor::IsAlive,
		"IsSelfActive", &Actor::IsSelfActive,
		"IsActive", &Actor::IsActive,
		"SetActive", &Actor::SetActive,
		"IsDescendantOf", &Actor::IsDescendantOf,
		"SetSleeping", &Actor::SetSleeping,
		"GetPrefabSource", &Actor::GetPrefabSource,
		"HasPrefabSource", &Actor::HasPrefabSource,

		/* Components Getters */
		"GetTransform", &Actor::GetComponent<CTransform>,
		"GetPhysicalObject", &Actor::GetComponent<CPhysicalObject>,
		"GetPhysicalBox", &Actor::GetComponent<CPhysicalBox>,
		"GetPhysicalSphere", &Actor::GetComponent<CPhysicalSphere>,
		"GetPhysicalCapsule", &Actor::GetComponent<CPhysicalCapsule>,
		"GetPhysicalCylinder", &Actor::GetComponent<CPhysicalCylinder>,
		"GetPhysicalPlane", &Actor::GetComponent<CPhysicalPlane>,
		"GetCamera", &Actor::GetComponent<CCamera>,
		"GetLight", &Actor::GetComponent<CLight>,
		"GetPointLight", &Actor::GetComponent<CPointLight>,
		"GetSpotLight", &Actor::GetComponent<CSpotLight>,
		"GetDirectionalLight", &Actor::GetComponent<CDirectionalLight>,
		"GetAmbientBoxLight", &Actor::GetComponent<CAmbientBoxLight>,
		"GetAmbientSphereLight", &Actor::GetComponent<CAmbientSphereLight>,
		"GetModelRenderer", &Actor::GetComponent<CModelRenderer>,
		"GetMaterialRenderer", &Actor::GetComponent<CMaterialRenderer>,
		"GetSkinnedMeshRenderer", &Actor::GetComponent<CSkinnedMeshRenderer>,
		"GetAudioSource", &Actor::GetComponent<CAudioSource>,
		"GetAudioListener", &Actor::GetComponent<CAudioListener>,
		"GetPostProcessStack", &Actor::GetComponent<CPostProcessStack>,
		"GetReflectionProbe", &Actor::GetComponent<CReflectionProbe>,

		/* Generic component access by name */
		"GetComponentByName", [](lua_State* p_luaState_, Actor& p_actor, const std::string& p_name) {
			return GetComponentByName(p_luaState_, p_actor, p_name);
		},
		"HasComponent", [](Actor& p_actor, const std::string& p_name) {
			return HasComponentByName(p_actor, p_name);
		},
		"RemoveComponent", [](Actor& p_actor, const std::string& p_name) {
			return RemoveComponentByName(p_actor, p_name);
		},

		/* Behaviours relatives */
		"GetBehaviour", [](Actor& p_actor, const std::string& p_name) {
			return FindBehaviourTable(p_actor, p_name);
		},

		/* Components Creators */
		"AddTransform", &Actor::AddComponent<CTransform>,
		"AddModelRenderer", &Actor::AddComponent<CModelRenderer>,
		"AddPhysicalBox", &Actor::AddComponent<CPhysicalBox>,
		"AddPhysicalSphere", &Actor::AddComponent<CPhysicalSphere>,
		"AddPhysicalCapsule", &Actor::AddComponent<CPhysicalCapsule>,
		"AddPhysicalCylinder", &Actor::AddComponent<CPhysicalCylinder>,
		"AddPhysicalPlane", &Actor::AddComponent<CPhysicalPlane>,
		"AddCamera", &Actor::AddComponent<CCamera>,
		"AddPointLight", &Actor::AddComponent<CPointLight>,
		"AddSpotLight", &Actor::AddComponent<CSpotLight>,
		"AddDirectionalLight", &Actor::AddComponent<CDirectionalLight>,
		"AddAmbientBoxLight", &Actor::AddComponent<CAmbientBoxLight>,
		"AddAmbientSphereLight", &Actor::AddComponent<CAmbientSphereLight>,
		"AddMaterialRenderer", &Actor::AddComponent<CMaterialRenderer>,
		"AddSkinnedMeshRenderer", &Actor::AddComponent<CSkinnedMeshRenderer>,
		"AddAudioSource", &Actor::AddComponent<CAudioSource>,
		"AddAudioListener", &Actor::AddComponent<CAudioListener>,
		"AddPostProcessStack", &Actor::AddComponent<CPostProcessStack>,
		"AddReflectionProbe", &Actor::AddComponent<CReflectionProbe>,

		/* Components Destructors */
		"RemoveModelRenderer", &Actor::RemoveComponent<CModelRenderer>,
		"RemovePhysicalBox", &Actor::RemoveComponent<CPhysicalBox>,
		"RemovePhysicalSphere", &Actor::RemoveComponent<CPhysicalSphere>,
		"RemovePhysicalCapsule", &Actor::RemoveComponent<CPhysicalCapsule>,
		"RemovePhysicalCylinder", &Actor::RemoveComponent<CPhysicalCylinder>,
		"RemovePhysicalPlane", &Actor::RemoveComponent<CPhysicalPlane>,
		"RemoveCamera", &Actor::RemoveComponent<CCamera>,
		"RemovePointLight", &Actor::RemoveComponent<CPointLight>,
		"RemoveSpotLight", &Actor::RemoveComponent<CSpotLight>,
		"RemoveDirectionalLight", &Actor::RemoveComponent<CDirectionalLight>,
		"RemoveAmbientBoxLight", &Actor::RemoveComponent<CAmbientBoxLight>,
		"RemoveAmbientSphereLight", &Actor::RemoveComponent<CAmbientSphereLight>,
		"RemoveMaterialRenderer", &Actor::RemoveComponent<CMaterialRenderer>,
		"RemoveSkinnedMeshRenderer", &Actor::RemoveComponent<CSkinnedMeshRenderer>,
		"RemoveAudioSource", &Actor::RemoveComponent<CAudioSource>,
		"RemoveAudioListener", &Actor::RemoveComponent<CAudioListener>,
		"RemovePostProcessStack", &Actor::RemoveComponent<CPostProcessStack>,
		"RemoveReflectionProbe", &Actor::RemoveComponent<CReflectionProbe>,

		/* Behaviour management */
		// NOTE: Behaviour is not a registered usertype (scripts manipulate the
		// plain Lua table instead), so AddBehaviour cannot return the C++
		// Behaviour&. It returns the behaviour's script table (or nil when the
		// script could not be loaded), matching GetBehaviour. A name without
		// extension gets ".lua" appended, like GetBehaviour's fallback.
		"AddBehaviour", [](Actor& p_actor, const std::string& p_name) -> sol::table {
			std::string scriptName = p_name;
			if (std::filesystem::path(scriptName).extension().empty())
			{
				scriptName += ".lua";
			}
			p_actor.AddBehaviour(scriptName);
			return FindBehaviourTable(p_actor, p_name);
		},
		"RemoveBehaviour", sol::overload(
			sol::resolve<bool(Behaviour&)>(&Actor::RemoveBehaviour),
			sol::resolve<bool(const std::string&)>(&Actor::RemoveBehaviour)
		)
	);
}
