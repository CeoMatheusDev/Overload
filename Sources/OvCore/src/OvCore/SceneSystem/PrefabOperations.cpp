/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <tinyxml2.h>

#include <OvDebug/Logger.h>
#include <OvCore/ECS/Actor.h>
#include <OvCore/SceneSystem/PrefabOperations.h>
#include <OvTools/Utils/GUID.h>

namespace
{
	using namespace OvCore;

	OvCore::SceneSystem::PrefabOperations::AssetPathResolver& GetResolverStorage()
	{
		static OvCore::SceneSystem::PrefabOperations::AssetPathResolver resolver;
		return resolver;
	}

	void NormalizePrefabSourcesRecursively(OvCore::ECS::Actor& p_actor, const std::string& p_inheritedPrefabSource)
	{
		if (p_actor.HasPrefabSource())
		{
			const std::string currentPrefabSource = p_actor.GetPrefabSource();

			if (currentPrefabSource == p_inheritedPrefabSource)
			{
				p_actor.SetPrefabSource("?");
			}
		}

		const std::string nextInheritedPrefabSource =
			p_actor.HasPrefabSource() ? p_actor.GetPrefabSource() : p_inheritedPrefabSource;

		for (auto* child : p_actor.GetChildren())
		{
			NormalizePrefabSourcesRecursively(*child, nextInheritedPrefabSource);
		}
	}

	void SerializeActorHierarchy(
		OvCore::ECS::Actor& p_actor,
		tinyxml2::XMLDocument& p_doc,
		tinyxml2::XMLNode& p_actorsRoot
	)
	{
		if (!p_actor.HasPrefabNodeGUID())
		{
			p_actor.SetPrefabNodeGUID(p_actor.GetGUID());
		}

		p_actor.OnSerialize(p_doc, &p_actorsRoot);

		for (auto* child : p_actor.GetChildren())
		{
			SerializeActorHierarchy(*child, p_doc, p_actorsRoot);
		}
	}

	/*
	* Extracts an actor element into a prefab snapshot.
	* Identity properties are skipped: they describe the instance, not the reusable content.
	*/
	OvCore::SceneSystem::PrefabNodeSnapshot ExtractSnapshot(
		const tinyxml2::XMLElement& p_actorElement,
		uint64_t p_nodeGUID
	)
	{
		OvCore::SceneSystem::PrefabNodeSnapshot snapshot;
		snapshot.nodeGUID = p_nodeGUID;

		for (const auto* child = p_actorElement.FirstChildElement(); child; child = child->NextSiblingElement())
		{
			const std::string name = child->Name();

			if (name == "components" || name == "behaviours" || name == "prefab_overrides")
			{
				continue;
			}

			if (OvCore::SceneSystem::IsPrefabIdentityProperty(name))
			{
				continue;
			}

			OvCore::SceneSystem::ToPropertyMap(*child, name, snapshot.actorProperties);
		}

		if (const auto* componentsNode = p_actorElement.FirstChildElement("components"))
		{
			for (const auto* component = componentsNode->FirstChildElement("component");
				component;
				component = component->NextSiblingElement("component"))
			{
				const auto* typeElement = component->FirstChildElement("type");

				if (!typeElement || !typeElement->GetText())
				{
					continue;
				}

				const auto* dataElement = component->FirstChildElement("data");

				snapshot.components[typeElement->GetText()] = dataElement
					? OvCore::SceneSystem::ToPropertyMap(*dataElement)
					: OvCore::SceneSystem::PrefabPropertyMap{};
			}
		}

		if (const auto* behavioursNode = p_actorElement.FirstChildElement("behaviours"))
		{
			for (const auto* behaviour = behavioursNode->FirstChildElement("behaviour");
				behaviour;
				behaviour = behaviour->NextSiblingElement("behaviour"))
			{
				const auto* typeElement = behaviour->FirstChildElement("type");

				if (!typeElement || !typeElement->GetText())
				{
					continue;
				}

				const auto* dataElement = behaviour->FirstChildElement("data");

				snapshot.behaviours[typeElement->GetText()] = dataElement
					? OvCore::SceneSystem::ToPropertyMap(*dataElement)
					: OvCore::SceneSystem::PrefabPropertyMap{};
			}
		}

		return snapshot;
	}

	void WriteUInt64Element(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode& p_parent, const char* p_name, uint64_t p_value)
	{
		auto* element = p_doc.NewElement(p_name);
		element->SetText(std::to_string(p_value).c_str());
		p_parent.InsertEndChild(element);
	}

	void WriteStringElement(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode& p_parent, const char* p_name, const std::string& p_value)
	{
		auto* element = p_doc.NewElement(p_name);
		element->SetText(p_value.c_str());
		p_parent.InsertEndChild(element);
	}
}

void OvCore::SceneSystem::PrefabOperations::SetAssetPathResolver(AssetPathResolver p_resolver)
{
	GetResolverStorage() = std::move(p_resolver);
}

bool OvCore::SceneSystem::PrefabOperations::HasAssetPathResolver()
{
	return static_cast<bool>(GetResolverStorage());
}

std::filesystem::path OvCore::SceneSystem::PrefabOperations::ResolveAssetPath(const std::string& p_resourcePath)
{
	if (const auto& resolver = GetResolverStorage())
	{
		return resolver(p_resourcePath);
	}

	return {};
}

std::unique_ptr<OvCore::SceneSystem::PrefabAsset> OvCore::SceneSystem::PrefabOperations::CreatePrefabFromActor(
	ECS::Actor& p_rootActor
)
{
	auto prefab = std::make_unique<PrefabAsset>();
	prefab->SetName(p_rootActor.GetName());

	std::function<void(ECS::Actor&, uint64_t)> appendActor = [&](ECS::Actor& p_actor, uint64_t p_parentNodeGUID)
	{
		uint64_t nodeGUID = p_actor.GetPrefabNodeGUID();

		if (nodeGUID == 0)
		{
			nodeGUID = OvTools::Utils::GenerateGUID();
		}

		/* The GUID is stored back on the actor so the hierarchy can be linked to the prefab */
		p_actor.SetPrefabNodeGUID(nodeGUID);

		tinyxml2::XMLDocument document;
		auto* root = document.NewElement("root");
		document.InsertFirstChild(root);
		p_actor.OnSerialize(document, root);

		PrefabNode node;
		node.guid = nodeGUID;
		node.parentGUID = p_parentNodeGUID;
		node.prefabSource = p_parentNodeGUID == 0 ? std::string{} : p_actor.GetPrefabSource();

		if (const auto* actorElement = root->FirstChildElement("actor"))
		{
			const auto snapshot = ExtractSnapshot(*actorElement, nodeGUID);
			node.actorProperties = snapshot.actorProperties;
			node.components = snapshot.components;
			node.behaviours = snapshot.behaviours;
		}

		prefab->AddNode(node);

		for (auto* child : p_actor.GetChildren())
		{
			appendActor(*child, nodeGUID);
		}
	};

	appendActor(p_rootActor, 0);

	return prefab;
}

bool OvCore::SceneSystem::PrefabOperations::SaveToFile(
	ECS::Actor& p_rootActor,
	const std::filesystem::path& p_outputPath,
	const std::string& p_prefabSource
)
{
	auto prefab = CreatePrefabFromActor(p_rootActor);

	if (!prefab || prefab->IsEmpty())
	{
		OVLOG_ERROR("Failed to save prefab \"" + p_outputPath.string() + "\": the hierarchy is empty.");
		return false;
	}

	if (!prefab->Save(p_outputPath))
	{
		OVLOG_ERROR("Failed to write prefab file \"" + p_outputPath.string() + "\".");
		return false;
	}

	const std::string prefabSource = p_prefabSource.empty()
		? p_outputPath.filename().generic_string()
		: p_prefabSource;

	SetRootPrefabSourceAndNormalizeChildren(p_rootActor, prefabSource);
	p_rootActor.ClearPrefabOverrides();

	return true;
}

std::unique_ptr<OvCore::SceneSystem::PrefabAsset> OvCore::SceneSystem::PrefabOperations::LoadPrefab(
	const std::filesystem::path& p_prefabPath,
	PrefabAsset::LoadReport* p_report
)
{
	return PrefabAsset::Load(p_prefabPath, p_report);
}

void OvCore::SceneSystem::PrefabOperations::SetRootPrefabSourceAndNormalizeChildren(
	ECS::Actor& p_rootActor,
	const std::string& p_newRootPrefabSource
)
{
	p_rootActor.SetPrefabSource(p_newRootPrefabSource);

	for (auto* child : p_rootActor.GetChildren())
	{
		NormalizePrefabSourcesRecursively(*child, p_newRootPrefabSource);
	}
}

OvCore::ECS::Actor* OvCore::SceneSystem::PrefabOperations::InstantiateFromFile(
	const std::filesystem::path& p_prefabPath,
	const std::function<ECS::Actor&(void)>& p_createActor
)
{
	PrefabAsset::LoadReport loadReport;
	auto prefab = PrefabAsset::Load(p_prefabPath, &loadReport);

	if (!prefab)
	{
		for (const auto& error : loadReport.errors)
		{
			OVLOG_ERROR("Failed to instantiate prefab: " + error);
		}

		return nullptr;
	}

	if (!p_createActor)
	{
		OVLOG_ERROR("Failed to instantiate prefab \"" + p_prefabPath.string() + "\": invalid actor factory callback.");
		return nullptr;
	}

	std::unordered_map<uint64_t, ECS::Actor*> sourceToInstance;
	ECS::Actor* instantiatedRoot = nullptr;

	for (const auto& node : prefab->GetNodes())
	{
		auto& newActor = p_createActor();

		PrefabNodeSnapshot snapshot = prefab->MakeSnapshot(node.guid);
		ApplySnapshot(newActor, snapshot);

		/* The instance owns its own identity, only the link to the prefab node is preserved */
		newActor.SetPrefabNodeGUID(node.guid);
		newActor.ClearPrefabOverrides();

		sourceToInstance[node.guid] = &newActor;

		if (node.parentGUID == 0 && !instantiatedRoot)
		{
			instantiatedRoot = &newActor;
		}
	}

	/* Rebuild the hierarchy */
	for (const auto& node : prefab->GetNodes())
	{
		if (node.parentGUID == 0)
		{
			continue;
		}

		const auto child = sourceToInstance.find(node.guid);
		const auto parent = sourceToInstance.find(node.parentGUID);

		if (child != sourceToInstance.end() && parent != sourceToInstance.end())
		{
			child->second->SetParent(*parent->second);
		}
	}

	if (!instantiatedRoot)
	{
		OVLOG_ERROR("Failed to instantiate prefab \"" + p_prefabPath.string() + "\": no root node.");
		return nullptr;
	}

	return instantiatedRoot;
}

OvCore::SceneSystem::PrefabNodeSnapshot OvCore::SceneSystem::PrefabOperations::SnapshotActor(const ECS::Actor& p_actor)
{
	tinyxml2::XMLDocument document;

	auto* root = document.NewElement("root");
	document.InsertFirstChild(root);

	const_cast<ECS::Actor&>(p_actor).OnSerialize(document, root);

	const auto* actorElement = root->FirstChildElement("actor");

	if (!actorElement)
	{
		return PrefabNodeSnapshot{};
	}

	return ExtractSnapshot(*actorElement, p_actor.GetPrefabNodeGUID() != 0 ? p_actor.GetPrefabNodeGUID() : p_actor.GetGUID());
}

bool OvCore::SceneSystem::PrefabOperations::ApplySnapshot(ECS::Actor& p_actor, const PrefabNodeSnapshot& p_snapshot)
{
	const auto overrides = p_actor.GetPrefabOverrides();

	tinyxml2::XMLDocument document;

	auto* root = document.NewElement("root");
	document.InsertFirstChild(root);

	auto* actorElement = document.NewElement("actor");
	root->InsertEndChild(actorElement);

	FromPropertyMap(p_snapshot.actorProperties, document, *actorElement);

	WriteUInt64Element(document, *actorElement, "id", static_cast<uint64_t>(p_actor.GetID()));
	WriteUInt64Element(document, *actorElement, "guid", p_actor.GetGUID());
	WriteUInt64Element(document, *actorElement, "parent", static_cast<uint64_t>(p_actor.GetParentID()));
	WriteUInt64Element(document, *actorElement, "prefab_node_guid", p_actor.GetPrefabNodeGUID());
	WriteStringElement(document, *actorElement, "prefab_source", p_actor.GetPrefabSource());

	auto* componentsNode = document.NewElement("components");
	actorElement->InsertEndChild(componentsNode);

	for (const auto& [type, properties] : p_snapshot.components)
	{
		auto* componentElement = document.NewElement("component");
		componentsNode->InsertEndChild(componentElement);

		WriteStringElement(document, *componentElement, "type", type);

		auto* dataElement = document.NewElement("data");
		componentElement->InsertEndChild(dataElement);
		FromPropertyMap(properties, document, *dataElement);
	}

	auto* behavioursNode = document.NewElement("behaviours");
	actorElement->InsertEndChild(behavioursNode);

	for (const auto& [type, properties] : p_snapshot.behaviours)
	{
		auto* behaviourElement = document.NewElement("behaviour");
		behavioursNode->InsertEndChild(behaviourElement);

		WriteStringElement(document, *behaviourElement, "type", type);

		auto* dataElement = document.NewElement("data");
		behaviourElement->InsertEndChild(dataElement);
		FromPropertyMap(properties, document, *dataElement);
	}

	p_actor.OnDeserialize(document, actorElement);
	p_actor.SetPrefabOverrides(overrides);

	return true;
}

OvCore::SceneSystem::PrefabOverrides OvCore::SceneSystem::PrefabOperations::ComputeOverrides(const ECS::Actor& p_actor)
{
	if (!p_actor.IsPrefabInstance() || !p_actor.ArePrefabOverridesTracked())
	{
		return PrefabOverrides{};
	}

	if (!HasAssetPathResolver())
	{
		OVLOG_WARNING("Cannot compute prefab overrides: no asset path resolver is defined.");
		return PrefabOverrides{};
	}

	const auto prefabPath = ResolveAssetPath(p_actor.GetPrefabSource());

	PrefabAsset::LoadReport report;
	auto prefab = PrefabAsset::Load(prefabPath, &report);

	if (!prefab)
	{
		OVLOG_WARNING("Cannot compute prefab overrides for \"" + p_actor.GetName() + "\": source prefab could not be loaded.");
		return PrefabOverrides{};
	}

	const auto nodeGUID = p_actor.GetPrefabNodeGUID() != 0 ? p_actor.GetPrefabNodeGUID() : prefab->GetRootGUID();
	const auto* node = prefab->FindNode(nodeGUID);

	if (!node)
	{
		OVLOG_WARNING("Cannot compute prefab overrides for \"" + p_actor.GetName() + "\": prefab node was not found in the source asset.");
		return PrefabOverrides{};
	}

	const auto baseSnapshot = prefab->MakeSnapshot(node->guid);
	const auto instanceSnapshot = SnapshotActor(p_actor);

	return PrefabOverrides::Compute(baseSnapshot, instanceSnapshot);
}

size_t OvCore::SceneSystem::PrefabOperations::UpdateOverrides(ECS::Actor& p_instanceRoot)
{
	size_t computed = 0;

	const std::function<void(ECS::Actor&)> visit = [&](ECS::Actor& p_actor)
	{
		if (p_actor.IsPrefabInstance() && p_actor.ArePrefabOverridesTracked() && p_actor.HasPrefabNodeGUID())
		{
			auto overrides = ComputeOverrides(p_actor);
			computed += overrides.GetOverrideCount();
			p_actor.SetPrefabOverrides(overrides.GetOverrides());
		}

		for (auto* child : p_actor.GetChildren())
		{
			visit(*child);
		}
	};

	visit(p_instanceRoot);

	return computed;
}

bool OvCore::SceneSystem::PrefabOperations::ApplyPrefabToActor(ECS::Actor& p_actor)
{
	if (!p_actor.HasPrefabSource() || !HasAssetPathResolver())
	{
		return false;
	}

	const auto prefabPath = ResolveAssetPath(p_actor.GetPrefabSource());
	PrefabAsset::LoadReport report;
	auto prefab = PrefabAsset::Load(prefabPath, &report);

	if (!prefab)
	{
		return false;
	}

	const auto nodeGUID = p_actor.GetPrefabNodeGUID() != 0 ? p_actor.GetPrefabNodeGUID() : prefab->GetRootGUID();
	const auto* node = prefab->FindNode(nodeGUID);

	if (!node)
	{
		return false;
	}

	const PrefabOverrides overrides{ p_actor.GetPrefabOverrides() };
	const auto effectiveSnapshot = overrides.Apply(*node);

	return ApplySnapshot(p_actor, effectiveSnapshot);
}

size_t OvCore::SceneSystem::PrefabOperations::ApplyPrefabUpdates(ECS::Actor& p_instanceRoot)
{
	return SynchronizeInstance(p_instanceRoot);
}

size_t OvCore::SceneSystem::PrefabOperations::SynchronizeInstance(
	ECS::Actor& p_instanceRoot,
	const PrefabSyncOptions& p_options
)
{
	if (!p_instanceRoot.HasPrefabSource())
	{
		return 0;
	}

	if (!HasAssetPathResolver())
	{
		OVLOG_WARNING("Cannot synchronize prefab instance \"" + p_instanceRoot.GetName() + "\": no asset path resolver is defined.");
		return 0;
	}

	PrefabAsset::LoadReport loadReport;
	auto prefab = PrefabAsset::Load(ResolveAssetPath(p_instanceRoot.GetPrefabSource()), &loadReport);

	if (!prefab || prefab->IsEmpty())
	{
		OVLOG_WARNING("Cannot synchronize prefab instance \"" + p_instanceRoot.GetName() + "\": source prefab could not be loaded.");
		return 0;
	}

	std::vector<ECS::Actor*> instanceActors{ &p_instanceRoot };
	p_instanceRoot.ForEachChildRecursive([&instanceActors](ECS::Actor& p_actor) { instanceActors.push_back(&p_actor); });

	std::unordered_map<uint64_t, ECS::Actor*> actorByNodeGUID;

	for (auto* actor : instanceActors)
	{
		if (actor->HasPrefabNodeGUID() && !actorByNodeGUID.contains(actor->GetPrefabNodeGUID()))
		{
			actorByNodeGUID[actor->GetPrefabNodeGUID()] = actor;
		}
	}

	const uint64_t rootNodeGUID = p_instanceRoot.GetPrefabNodeGUID() != 0
		? p_instanceRoot.GetPrefabNodeGUID()
		: prefab->GetRootGUID();

	actorByNodeGUID[rootNodeGUID] = &p_instanceRoot;

	size_t changes = 0;

	/* 1. Update (or create) every node of the prefab */
	for (const auto& node : prefab->GetNodes())
	{
		ECS::Actor* actor = actorByNodeGUID.contains(node.guid) ? actorByNodeGUID[node.guid] : nullptr;

		if (!actor)
		{
			if (!p_options.createActor)
			{
				OVLOG_WARNING("Prefab node \"" + node.GetName() + "\" is missing from the instance but cannot be created.");
				continue;
			}

			actor = &p_options.createActor();
			actor->SetPrefabNodeGUID(node.guid);
			actor->ClearPrefabOverrides();
			actorByNodeGUID[node.guid] = actor;
		}

		const PrefabOverrides overrides{ actor->GetPrefabOverrides() };

		ApplySnapshot(*actor, overrides.Apply(node));
		actor->SetPrefabNodeGUID(node.guid);

		++changes;
	}

	/* 2. Rebuild the hierarchy from the prefab */
	for (const auto& node : prefab->GetNodes())
	{
		if (node.parentGUID == 0)
		{
			continue;
		}

		const auto child = actorByNodeGUID.find(node.guid);
		const auto parent = actorByNodeGUID.find(node.parentGUID);

		if (child == actorByNodeGUID.end() || parent == actorByNodeGUID.end())
		{
			continue;
		}

		if (child->second->GetParent() != parent->second)
		{
			child->second->SetParent(*parent->second);
			++changes;
		}
	}

	/* 3. Remove actors that are not part of the prefab anymore */
	for (auto* actor : instanceActors)
	{
		if (actor == &p_instanceRoot || !actor->HasPrefabNodeGUID())
		{
			continue;
		}

		if (prefab->FindNode(actor->GetPrefabNodeGUID()))
		{
			continue;
		}

		if (p_options.destroyActor)
		{
			p_options.destroyActor(*actor);
		}
		else
		{
			actor->MarkAsDestroy();
		}

		++changes;
	}

	return changes;
}

size_t OvCore::SceneSystem::PrefabOperations::RevertOverrides(ECS::Actor& p_instanceRoot)
{
	size_t reverted = 0;

	if (p_instanceRoot.HasPrefabSource())
	{
		p_instanceRoot.ClearPrefabOverrides();

		if (ApplyPrefabToActor(p_instanceRoot))
		{
			++reverted;
		}
	}

	p_instanceRoot.ForEachChildRecursive([&reverted](ECS::Actor& p_actor)
	{
		if (p_actor.HasPrefabSource())
		{
			p_actor.ClearPrefabOverrides();

			if (ApplyPrefabToActor(p_actor))
			{
				++reverted;
			}
		}
	});

	return reverted;
}

void OvCore::SceneSystem::PrefabOperations::UnpackPrefab(ECS::Actor& p_instanceRoot)
{
	p_instanceRoot.UnpackPrefab(true);
}
