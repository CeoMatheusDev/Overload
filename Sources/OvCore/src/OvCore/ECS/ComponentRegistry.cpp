/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <map>
#include <string_view>

#include <OvDebug/Logger.h>
#include <OvCore/ECS/ComponentRegistry.h>
#include <OvCore/ECS/Actor.h>

#include <OvCore/ECS/Components/CAmbientBoxLight.h>
#include <OvCore/ECS/Components/CAmbientSphereLight.h>
#include <OvCore/ECS/Components/CAudioListener.h>
#include <OvCore/ECS/Components/CAudioSource.h>
#include <OvCore/ECS/Components/CCamera.h>
#include <OvCore/ECS/Components/CDirectionalLight.h>
#include <OvCore/ECS/Components/CMaterialRenderer.h>
#include <OvCore/ECS/Components/CModelRenderer.h>
#include <OvCore/ECS/Components/CCharacterController.h>
#include <OvCore/ECS/Components/CJoint.h>
#include <OvCore/ECS/Components/CPhysicalBox.h>
#include <OvCore/ECS/Components/CPhysicalConvex.h>
#include <OvCore/ECS/Components/CPhysicalMesh.h>
#include <OvCore/ECS/Components/CPhysicalCapsule.h>
#include <OvCore/ECS/Components/CPhysicalSphere.h>
#include <OvCore/ECS/Components/CPointLight.h>
#include <OvCore/ECS/Components/CPostProcessStack.h>
#include <OvCore/ECS/Components/CReflectionProbe.h>
#include <OvCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <OvCore/ECS/Components/CSpotLight.h>
#include <OvCore/ECS/Components/CTransform.h>

namespace
{
	using Registry = std::map<std::string, OvCore::ECS::ComponentRegistry::Entry>;

	Registry& GetStorage()
	{
		static Registry registry;
		return registry;
	}

	bool g_builtinComponentsRegistered = false;

	template<typename T>
	void RegisterComponent(const std::string& p_displayName, int p_priority)
	{
		OvCore::ECS::ComponentRegistry::Register(
			std::string{ OvCore::ECS::Components::ComponentTraits<T>::Name },
			p_displayName,
			[](OvCore::ECS::Actor& p_actor) -> OvCore::ECS::Components::AComponent*
			{
				return &p_actor.AddComponent<T>();
			},
			p_priority
		);
	}
}

void OvCore::ECS::ComponentRegistry::Register(
	const std::string& p_typeName,
	const std::string& p_displayName,
	Factory p_factory,
	int p_priority
)
{
	if (p_typeName.empty() || !p_factory)
	{
		OVLOG_ERROR("Failed to register a component type: name and factory are required.");
		return;
	}

	if (auto found = GetStorage().find(p_typeName); found != GetStorage().end())
	{
		OVLOG_WARNING("Component type \"" + p_typeName + "\" is already registered, replacing the previous registration.");
	}

	GetStorage()[p_typeName] = Entry{ p_typeName, p_displayName, std::move(p_factory), p_priority };
}

bool OvCore::ECS::ComponentRegistry::Unregister(const std::string& p_typeName)
{
	return GetStorage().erase(p_typeName) > 0;
}

bool OvCore::ECS::ComponentRegistry::IsRegistered(const std::string& p_typeName)
{
	RegisterBuiltinComponents();
	return GetStorage().contains(p_typeName);
}

const OvCore::ECS::ComponentRegistry::Entry* OvCore::ECS::ComponentRegistry::GetEntry(const std::string& p_typeName)
{
	RegisterBuiltinComponents();

	const auto found = GetStorage().find(p_typeName);
	return found != GetStorage().end() ? &found->second : nullptr;
}

std::vector<OvCore::ECS::ComponentRegistry::Entry> OvCore::ECS::ComponentRegistry::GetEntries()
{
	RegisterBuiltinComponents();

	std::vector<Entry> entries;
	entries.reserve(GetStorage().size());

	for (const auto& [name, entry] : GetStorage())
	{
		static_cast<void>(name);
		entries.push_back(entry);
	}

	std::sort(entries.begin(), entries.end(), [](const Entry& p_lhs, const Entry& p_rhs)
	{
		if (p_lhs.priority != p_rhs.priority)
		{
			return p_lhs.priority < p_rhs.priority;
		}

		return p_lhs.displayName < p_rhs.displayName;
	});

	return entries;
}

OvCore::ECS::Components::AComponent* OvCore::ECS::ComponentRegistry::Create(const std::string& p_typeName, Actor& p_owner)
{
	const auto* entry = GetEntry(p_typeName);

	if (!entry)
	{
		OVLOG_WARNING("Cannot create component \"" + p_typeName + "\": type is not registered.");
		return nullptr;
	}

	auto* component = entry->factory(p_owner);

	if (!component)
	{
		OVLOG_ERROR("The factory of component \"" + p_typeName + "\" returned nullptr.");
	}

	return component;
}

void OvCore::ECS::ComponentRegistry::RegisterBuiltinComponents()
{
	if (g_builtinComponentsRegistered)
	{
		return;
	}

	g_builtinComponentsRegistered = true;

	/* The transform is created with the actor, its factory must return the existing instance */
	Register(
		std::string{ Components::ComponentTraits<Components::CTransform>::Name },
		"Transform",
		[](Actor& p_actor) -> Components::AComponent* { return &p_actor.transform; },
		0
	);

	RegisterComponent<Components::CModelRenderer>("Model Renderer", 10);
	RegisterComponent<Components::CMaterialRenderer>("Material Renderer", 11);
	RegisterComponent<Components::CSkinnedMeshRenderer>("Skinned Mesh Renderer", 12);
	RegisterComponent<Components::CCamera>("Camera", 20);
	RegisterComponent<Components::CDirectionalLight>("Directional Light", 30);
	RegisterComponent<Components::CPointLight>("Point Light", 31);
	RegisterComponent<Components::CSpotLight>("Spot Light", 32);
	RegisterComponent<Components::CAmbientBoxLight>("Ambient Box Light", 33);
	RegisterComponent<Components::CAmbientSphereLight>("Ambient Sphere Light", 34);
	RegisterComponent<Components::CPhysicalBox>("Physical Box", 40);
	RegisterComponent<Components::CPhysicalSphere>("Physical Sphere", 41);
	RegisterComponent<Components::CPhysicalCapsule>("Physical Capsule", 42);
	RegisterComponent<Components::CPhysicalMesh>("Physical Mesh", 43);
	RegisterComponent<Components::CPhysicalConvex>("Physical Convex", 44);
	RegisterComponent<Components::CCharacterController>("Character Controller", 45);
	RegisterComponent<Components::CJoint>("Joint", 46);
	RegisterComponent<Components::CAudioSource>("Audio Source", 50);
	RegisterComponent<Components::CAudioListener>("Audio Listener", 51);
	RegisterComponent<Components::CPostProcessStack>("Post Process Stack", 60);
	RegisterComponent<Components::CReflectionProbe>("Reflection Probe", 61);
}

bool OvCore::ECS::ComponentRegistry::AreBuiltinComponentsRegistered()
{
	return g_builtinComponentsRegistered;
}
