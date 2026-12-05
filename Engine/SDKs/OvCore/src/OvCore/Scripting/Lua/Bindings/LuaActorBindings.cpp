/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <filesystem>
#include <format>
#include <string>

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/Behaviour.h>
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
#include <OvCore/ECS/Components/CPhysicalSphere.h>
#include <OvCore/ECS/Components/CPointLight.h>
#include <OvCore/ECS/Components/CPostProcessStack.h>
#include <OvCore/ECS/Components/CReflectionProbe.h>
#include <OvCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <OvCore/ECS/Components/CSpotLight.h>
#include <OvCore/ECS/Components/CTransform.h>
#include <OvCore/Scripting/Lua/LuaScript.h>
#include <OvCore/Scripting/Lua/LuauBinding.h>

namespace
{
	/**
	* Returns the script table of a behaviour attached to an actor. The table is
	* resolved every call because Luau scripts may be reloaded at runtime.
	*/
	int GetBehaviourThunk(lua_State* p_state)
	{
		using namespace OvCore::ECS;
		using namespace OvCore::ECS::Components;

		auto* actor = OvCore::Scripting::Luau::Check<Actor>(p_state, 1);
		const std::string requested = luaL_checkstring(p_state, 2);

		Behaviour* behaviour = nullptr;
		for (auto& [key, candidate] : actor->GetBehaviours())
		{
			if (std::filesystem::path(candidate.name).stem().string() == requested)
			{
				behaviour = &candidate;
				break;
			}
		}

		if (!behaviour)
			behaviour = actor->GetBehaviour(requested);

		if (!behaviour && std::filesystem::path(requested).extension().empty())
			behaviour = actor->GetBehaviour(requested + ".lua");

		if (behaviour)
		{
			if (auto script = behaviour->GetScript())
			{
				auto& luaScript = static_cast<OvCore::Scripting::LuaScript&>(script.value());
				const auto& context = luaScript.GetContext();
				if (context.state && context.tableRef != LUA_NOREF)
				{
					lua_getref(p_state, context.tableRef);
					return 1;
				}
			}
		}

		lua_pushnil(p_state);
		return 1;
	}
}

void BindLuaActor(lua_State* p_luaState)
{
	using namespace OvCore::ECS;
	using namespace OvCore::ECS::Components;
	using OvCore::Scripting::Luau::Class;
	using OvCore::Scripting::Luau::Overload;

	Class<Actor>(p_luaState, "Actor")
		/* Methods */
		.Method("GetName", &Actor::GetName)
		.Method("SetName", &Actor::SetName)
		.Method("GetTag", &Actor::GetTag)
		.Method("GetChildren", &Actor::GetChildren)
		.Method("FindChild", &Actor::FindChild)
		.Method("SetTag", &Actor::SetTag)
		.Method("GetID", &Actor::GetID)
		.Method("GetGUID", [](Actor& p_actor) { return std::format("{:016X}", p_actor.GetGUID()); })
		.Method("GetParent", &Actor::GetParent)
		.Method("SetParent", &Actor::SetParent)
		.Method("DetachFromParent", &Actor::DetachFromParent)
		.Method("Destroy", &Actor::MarkAsDestroy)
		.Method("IsSelfActive", &Actor::IsSelfActive)
		.Method("IsActive", &Actor::IsActive)
		.Method("SetActive", &Actor::SetActive)
		.Method("IsDescendantOf", &Actor::IsDescendantOf)

		/* Components Getters */
		.Method("GetTransform", &Actor::GetComponent<CTransform>)
		.Method("GetPhysicalObject", &Actor::GetComponent<CPhysicalObject>)
		.Method("GetPhysicalBox", &Actor::GetComponent<CPhysicalBox>)
		.Method("GetPhysicalSphere", &Actor::GetComponent<CPhysicalSphere>)
		.Method("GetPhysicalCapsule", &Actor::GetComponent<CPhysicalCapsule>)
		.Method("GetCamera", &Actor::GetComponent<CCamera>)
		.Method("GetLight", &Actor::GetComponent<CLight>)
		.Method("GetPointLight", &Actor::GetComponent<CPointLight>)
		.Method("GetSpotLight", &Actor::GetComponent<CSpotLight>)
		.Method("GetDirectionalLight", &Actor::GetComponent<CDirectionalLight>)
		.Method("GetAmbientBoxLight", &Actor::GetComponent<CAmbientBoxLight>)
		.Method("GetAmbientSphereLight", &Actor::GetComponent<CAmbientSphereLight>)
		.Method("GetModelRenderer", &Actor::GetComponent<CModelRenderer>)
		.Method("GetMaterialRenderer", &Actor::GetComponent<CMaterialRenderer>)
		.Method("GetSkinnedMeshRenderer", &Actor::GetComponent<CSkinnedMeshRenderer>)
		.Method("GetAudioSource", &Actor::GetComponent<CAudioSource>)
		.Method("GetAudioListener", &Actor::GetComponent<CAudioListener>)
		.Method("GetPostProcessStack", &Actor::GetComponent<CPostProcessStack>)
		.Method("GetReflectionProbe", &Actor::GetComponent<CReflectionProbe>)

		/* Behaviours relatives */
		.Method("GetBehaviour", &GetBehaviourThunk)

		/* Components Creators */
		.Method("AddTransform", &Actor::AddComponent<CTransform>)
		.Method("AddModelRenderer", &Actor::AddComponent<CModelRenderer>)
		.Method("AddPhysicalBox", &Actor::AddComponent<CPhysicalBox>)
		.Method("AddPhysicalSphere", &Actor::AddComponent<CPhysicalSphere>)
		.Method("AddPhysicalCapsule", &Actor::AddComponent<CPhysicalCapsule>)
		.Method("AddCamera", &Actor::AddComponent<CCamera>)
		.Method("AddPointLight", &Actor::AddComponent<CPointLight>)
		.Method("AddSpotLight", &Actor::AddComponent<CSpotLight>)
		.Method("AddDirectionalLight", &Actor::AddComponent<CDirectionalLight>)
		.Method("AddAmbientBoxLight", &Actor::AddComponent<CAmbientBoxLight>)
		.Method("AddAmbientSphereLight", &Actor::AddComponent<CAmbientSphereLight>)
		.Method("AddMaterialRenderer", &Actor::AddComponent<CMaterialRenderer>)
		.Method("AddSkinnedMeshRenderer", &Actor::AddComponent<CSkinnedMeshRenderer>)
		.Method("AddAudioSource", &Actor::AddComponent<CAudioSource>)
		.Method("AddAudioListener", &Actor::AddComponent<CAudioListener>)
		.Method("AddPostProcessStack", &Actor::AddComponent<CPostProcessStack>)
		.Method("AddReflectionProbe", &Actor::AddComponent<CReflectionProbe>)

		/* Components Destructors */
		.Method("RemoveModelRenderer", &Actor::RemoveComponent<CModelRenderer>)
		.Method("RemovePhysicalBox", &Actor::RemoveComponent<CPhysicalBox>)
		.Method("RemovePhysicalSphere", &Actor::RemoveComponent<CPhysicalSphere>)
		.Method("RemovePhysicalCapsule", &Actor::RemoveComponent<CPhysicalCapsule>)
		.Method("RemoveCamera", &Actor::RemoveComponent<CCamera>)
		.Method("RemovePointLight", &Actor::RemoveComponent<CPointLight>)
		.Method("RemoveSpotLight", &Actor::RemoveComponent<CSpotLight>)
		.Method("RemoveDirectionalLight", &Actor::RemoveComponent<CDirectionalLight>)
		.Method("RemoveAmbientBoxLight", &Actor::RemoveComponent<CAmbientBoxLight>)
		.Method("RemoveAmbientSphereLight", &Actor::RemoveComponent<CAmbientSphereLight>)
		.Method("RemoveMaterialRenderer", &Actor::RemoveComponent<CMaterialRenderer>)
		.Method("RemoveSkinnedMeshRenderer", &Actor::RemoveComponent<CSkinnedMeshRenderer>)
		.Method("RemoveAudioSource", &Actor::RemoveComponent<CAudioSource>)
		.Method("RemoveAudioListener", &Actor::RemoveComponent<CAudioListener>)
		.Method("RemovePostProcessStack", &Actor::RemoveComponent<CPostProcessStack>)
		.Method("RemoveReflectionProbe", &Actor::RemoveComponent<CReflectionProbe>)

		/* Behaviour management */
		.Method("AddBehaviour", &Actor::AddBehaviour)
		.Method("RemoveBehaviour", Overload(
			[](Actor& actor, Behaviour& behaviour) {
				return &behaviour.owner == &actor && actor.QueueBehaviourRemoval(behaviour.name);
			},
			[](Actor& actor, const std::string& name) { return actor.QueueBehaviourRemoval(name); }
		));
}
