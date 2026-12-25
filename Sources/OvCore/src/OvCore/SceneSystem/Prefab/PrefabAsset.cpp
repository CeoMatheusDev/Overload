/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <charconv>
#include <unordered_set>

#include <tinyxml2.h>

#include <OvCore/SceneSystem/Prefab/PrefabAsset.h>
#include <OvCore/Helpers/XmlUtils.h>
#include <OvTools/Utils/GUID.h>

namespace
{
	using namespace OvCore::SceneSystem;

	std::string ReadElementText(const tinyxml2::XMLElement& p_parent, const char* p_name)
	{
		if (const auto* element = p_parent.FirstChildElement(p_name))
		{
			if (const char* text = element->GetText())
			{
				return text;
			}
		}

		if (const char* attribute = p_parent.Attribute(p_name))
		{
			return attribute;
		}

		return {};
	}

	bool ReadElementUInt64(const tinyxml2::XMLElement& p_parent, const char* p_name, uint64_t& p_value)
	{
		const std::string text = ReadElementText(p_parent, p_name);

		if (text.empty())
		{
			p_value = 0;
			return false;
		}

		const auto result = std::from_chars(text.data(), text.data() + text.size(), p_value);
		return result.ec == std::errc{};
	}

	bool ReadElementInt64(const tinyxml2::XMLElement& p_parent, const char* p_name, int64_t& p_value)
	{
		const std::string text = ReadElementText(p_parent, p_name);

		if (text.empty())
		{
			p_value = 0;
			return false;
		}

		const auto result = std::from_chars(text.data(), text.data() + text.size(), p_value);
		return result.ec == std::errc{};
	}

	std::vector<const tinyxml2::XMLElement*> CollectActors(const tinyxml2::XMLElement& p_searchRoot)
	{
		std::vector<const tinyxml2::XMLElement*> actors;

		if (const auto* actorsNode = p_searchRoot.FirstChildElement("actors"))
		{
			for (const auto* actor = actorsNode->FirstChildElement("actor"); actor; actor = actor->NextSiblingElement("actor"))
			{
				actors.push_back(actor);
			}
		}
		else
		{
			for (const auto* actor = p_searchRoot.FirstChildElement("actor"); actor; actor = actor->NextSiblingElement("actor"))
			{
				actors.push_back(actor);
			}
		}

		return actors;
	}
}

std::unique_ptr<OvCore::SceneSystem::PrefabAsset> OvCore::SceneSystem::PrefabAsset::Load(
	const std::filesystem::path& p_path,
	LoadReport* p_report
)
{
	LoadReport report;

	const auto fail = [&report, p_report](ELoadError p_error, const std::string& p_message) -> std::unique_ptr<PrefabAsset>
	{
		report.succeeded = false;
		report.error = p_error;
		report.errors.push_back(p_message);

		if (p_report)
		{
			*p_report = report;
		}

		return nullptr;
	};

	if (!std::filesystem::exists(p_path))
	{
		return fail(ELoadError::FILE_NOT_FOUND, "Prefab file \"" + p_path.string() + "\" does not exist.");
	}

	tinyxml2::XMLDocument document;

	if (document.LoadFile(p_path.string().c_str()) != tinyxml2::XML_SUCCESS)
	{
		return fail(ELoadError::PARSE_ERROR, "Failed to parse prefab file \"" + p_path.string() + "\".");
	}

	const auto* root = document.RootElement();

	if (!root)
	{
		return fail(ELoadError::PARSE_ERROR, "Prefab file \"" + p_path.string() + "\" is empty.");
	}

	/* Recent files wrap the prefab in a <prefab> node, older ones directly store <actors> under <root> */
	const auto* prefabElement = root->FirstChildElement("prefab");
	const auto* contentElement = prefabElement ? prefabElement : root;

	auto asset = std::unique_ptr<PrefabAsset>(new PrefabAsset());
	asset->m_sourcePath = p_path;
	asset->m_version = prefabElement ? prefabElement->UnsignedAttribute("version", kFormatVersion) : kFormatVersion;

	if (const char* name = prefabElement ? prefabElement->Attribute("name") : root->Attribute("name"))
	{
		asset->m_name = name;
	}
	else
	{
		asset->m_name = p_path.stem().string();
	}

	const auto actorElements = CollectActors(*contentElement);

	if (actorElements.empty())
	{
		return fail(ELoadError::NO_ACTOR, "Prefab file \"" + p_path.string() + "\" does not contain any actor.");
	}

	struct ParsedActor
	{
		int64_t sourceID = 0;
		int64_t parentSourceID = 0;
		PrefabNode node;
	};

	std::vector<ParsedActor> parsedActors;
	std::unordered_set<uint64_t> usedGUIDs;

	for (const auto* actorElement : actorElements)
	{
		ParsedActor parsed;
		auto& node = parsed.node;

		ReadElementInt64(*actorElement, "id", parsed.sourceID);
		ReadElementInt64(*actorElement, "parent", parsed.parentSourceID);

		node.prefabSource = ReadElementText(*actorElement, "prefab_source");

		uint64_t guid = 0;

		if (!ReadElementUInt64(*actorElement, "prefab_node_guid", guid) || guid == 0)
		{
			ReadElementUInt64(*actorElement, "guid", guid);
		}

		if (guid == 0 || usedGUIDs.contains(guid))
		{
			const uint64_t previousGUID = guid;
			guid = OvTools::Utils::GenerateGUID();

			report.warnings.push_back(
				"Prefab node \"" + ReadElementText(*actorElement, "name") + "\" " +
				(previousGUID == 0 ? "has no GUID, a new one was generated." : "shares its GUID with another node, a new one was generated.")
			);
		}

		usedGUIDs.insert(guid);
		node.guid = guid;

		/* Actor level properties (name, tag, active...) */
		for (const auto* child = actorElement->FirstChildElement(); child; child = child->NextSiblingElement())
		{
			const std::string name = child->Name();

			if (IsPrefabIdentityProperty(name) || name == "prefab_source")
			{
				continue;
			}

			ToPropertyMap(*child, name, node.actorProperties);
		}

		/* Components */
		if (const auto* componentsNode = actorElement->FirstChildElement("components"))
		{
			for (const auto* component = componentsNode->FirstChildElement("component"); component; component = component->NextSiblingElement("component"))
			{
				const std::string type = ReadElementText(*component, "type");

				if (type.empty())
				{
					report.warnings.push_back("A component without type was ignored while loading \"" + p_path.string() + "\".");
					continue;
				}

				if (const auto* data = component->FirstChildElement("data"))
				{
					node.components[type] = ToPropertyMap(*data);
				}
				else
				{
					node.components[type] = PrefabPropertyMap{};
				}
			}
		}

		/* Behaviours */
		if (const auto* behavioursNode = actorElement->FirstChildElement("behaviours"))
		{
			for (const auto* behaviour = behavioursNode->FirstChildElement("behaviour"); behaviour; behaviour = behaviour->NextSiblingElement("behaviour"))
			{
				const std::string type = ReadElementText(*behaviour, "type");

				if (type.empty())
				{
					continue;
				}

				if (const auto* data = behaviour->FirstChildElement("data"))
				{
					node.behaviours[type] = ToPropertyMap(*data);
				}
				else
				{
					node.behaviours[type] = PrefabPropertyMap{};
				}
			}
		}

		parsedActors.push_back(std::move(parsed));
	}

	asset->m_nodes.reserve(parsedActors.size());

	for (auto& parsed : parsedActors)
	{
		asset->m_nodes.push_back(std::move(parsed.node));
	}

	/* Rebuild the hierarchy from the source ids stored in the file */
	std::unordered_map<int64_t, size_t> sourceIDToIndex;

	for (size_t index = 0; index < parsedActors.size(); ++index)
	{
		sourceIDToIndex[parsedActors[index].sourceID] = index;
	}

	for (size_t index = 0; index < parsedActors.size(); ++index)
	{
		const int64_t parentSourceID = parsedActors[index].parentSourceID;

		if (parentSourceID == 0)
		{
			continue;
		}

		const auto found = sourceIDToIndex.find(parentSourceID);

		if (found == sourceIDToIndex.end())
		{
			report.warnings.push_back("Prefab node \"" + asset->m_nodes[index].GetName() + "\" references a parent that does not exist.");
			continue;
		}

		asset->m_nodes[index].parentGUID = asset->m_nodes[found->second].guid;
	}

	asset->RebuildIndex();
	asset->RebuildHierarchy();

	report.succeeded = true;

	if (p_report)
	{
		*p_report = report;
	}

	return asset;
}

bool OvCore::SceneSystem::PrefabAsset::Save(const std::filesystem::path& p_path)
{
	tinyxml2::XMLDocument document;

	document.InsertFirstChild(document.NewDeclaration());

	auto* root = document.NewElement("root");
	document.InsertEndChild(root);

	auto* prefabElement = document.NewElement("prefab");
	prefabElement->SetAttribute("version", static_cast<unsigned>(kFormatVersion));

	if (!m_name.empty())
	{
		prefabElement->SetAttribute("name", m_name.c_str());
	}

	root->InsertEndChild(prefabElement);

	auto* actorsNode = document.NewElement("actors");
	prefabElement->InsertEndChild(actorsNode);

	std::unordered_map<uint64_t, int64_t> sourceIDs;

	for (size_t index = 0; index < m_nodes.size(); ++index)
	{
		sourceIDs[m_nodes[index].guid] = static_cast<int64_t>(index) + 1;
	}

	for (const auto& node : m_nodes)
	{
		auto* actorElement = document.NewElement("actor");
		actorsNode->InsertEndChild(actorElement);

		/* Actor level properties */
		FromPropertyMap(node.actorProperties, document, *actorElement);

		auto* guidNode = document.NewElement("guid");
		guidNode->SetText(std::to_string(node.guid).c_str());
		actorElement->InsertEndChild(guidNode);

		auto* prefabNodeGUID = document.NewElement("prefab_node_guid");
		prefabNodeGUID->SetText(std::to_string(node.guid).c_str());
		actorElement->InsertEndChild(prefabNodeGUID);

		auto* idNode = document.NewElement("id");
		idNode->SetText(std::to_string(sourceIDs[node.guid]).c_str());
		actorElement->InsertEndChild(idNode);

		auto* parentNode = document.NewElement("parent");
		parentNode->SetText(std::to_string(node.parentGUID != 0 && sourceIDs.contains(node.parentGUID) ? sourceIDs[node.parentGUID] : 0).c_str());
		actorElement->InsertEndChild(parentNode);

		if (!node.prefabSource.empty())
		{
			auto* sourceNode = document.NewElement("prefab_source");
			sourceNode->SetText(node.prefabSource.c_str());
			actorElement->InsertEndChild(sourceNode);
		}

		auto* componentsNode = document.NewElement("components");
		actorElement->InsertEndChild(componentsNode);

		for (const auto& [type, properties] : node.components)
		{
			auto* componentElement = document.NewElement("component");
			componentsNode->InsertEndChild(componentElement);

			auto* typeElement = document.NewElement("type");
			typeElement->SetText(type.c_str());
			componentElement->InsertEndChild(typeElement);

			auto* dataElement = document.NewElement("data");
			componentElement->InsertEndChild(dataElement);

			FromPropertyMap(properties, document, *dataElement);
		}

		auto* behavioursNode = document.NewElement("behaviours");
		actorElement->InsertEndChild(behavioursNode);

		for (const auto& [type, properties] : node.behaviours)
		{
			auto* behaviourElement = document.NewElement("behaviour");
			behavioursNode->InsertEndChild(behaviourElement);

			auto* typeElement = document.NewElement("type");
			typeElement->SetText(type.c_str());
			behaviourElement->InsertEndChild(typeElement);

			auto* dataElement = document.NewElement("data");
			behaviourElement->InsertEndChild(dataElement);

			FromPropertyMap(properties, document, *dataElement);
		}
	}

	std::error_code error;
	std::filesystem::create_directories(p_path.parent_path(), error);

	if (document.SaveFile(p_path.string().c_str()) != tinyxml2::XML_SUCCESS)
	{
		return false;
	}

	m_sourcePath = p_path;
	return true;
}

bool OvCore::SceneSystem::PrefabAsset::Save()
{
	return !m_sourcePath.empty() && Save(m_sourcePath);
}

const OvCore::SceneSystem::PrefabNode* OvCore::SceneSystem::PrefabAsset::FindNode(uint64_t p_guid) const
{
	const auto found = m_index.find(p_guid);
	return found != m_index.end() ? &m_nodes[found->second] : nullptr;
}

OvCore::SceneSystem::PrefabNode* OvCore::SceneSystem::PrefabAsset::FindNode(uint64_t p_guid)
{
	const auto found = m_index.find(p_guid);
	return found != m_index.end() ? &m_nodes[found->second] : nullptr;
}

const std::vector<OvCore::SceneSystem::PrefabNode>& OvCore::SceneSystem::PrefabAsset::GetNodes() const
{
	return m_nodes;
}

void OvCore::SceneSystem::PrefabAsset::AddNode(PrefabNode p_node)
{
	if (m_rootGUID == 0 && p_node.parentGUID == 0)
	{
		m_rootGUID = p_node.guid;
	}

	m_nodes.push_back(std::move(p_node));
	RebuildIndex();
	RebuildHierarchy();
}

const OvCore::SceneSystem::PrefabNode* OvCore::SceneSystem::PrefabAsset::GetRootNode() const
{
	return m_rootGUID != 0 ? FindNode(m_rootGUID) : nullptr;
}

uint64_t OvCore::SceneSystem::PrefabAsset::GetRootGUID() const
{
	return m_rootGUID;
}

const std::filesystem::path& OvCore::SceneSystem::PrefabAsset::GetSourcePath() const
{
	return m_sourcePath;
}

void OvCore::SceneSystem::PrefabAsset::SetSourcePath(const std::filesystem::path& p_sourcePath)
{
	m_sourcePath = p_sourcePath;

	if (m_name.empty() || m_name == m_sourcePath.stem().string())
	{
		m_name = p_sourcePath.stem().string();
	}
}

std::string OvCore::SceneSystem::PrefabAsset::GetName() const
{
	return m_name.empty() ? m_sourcePath.stem().string() : m_name;
}

void OvCore::SceneSystem::PrefabAsset::SetName(const std::string& p_name)
{
	m_name = p_name;
}

uint32_t OvCore::SceneSystem::PrefabAsset::GetVersion() const
{
	return m_version;
}

std::vector<std::string> OvCore::SceneSystem::PrefabAsset::GetNestedPrefabSources() const
{
	std::vector<std::string> sources;

	for (const auto& node : m_nodes)
	{
		if (node.IsNestedPrefab() && std::find(sources.begin(), sources.end(), node.prefabSource) == sources.end())
		{
			sources.push_back(node.prefabSource);
		}
	}

	return sources;
}

OvCore::SceneSystem::PrefabNodeSnapshot OvCore::SceneSystem::PrefabAsset::MakeSnapshot(uint64_t p_nodeGUID) const
{
	PrefabNodeSnapshot snapshot;

	const auto* node = FindNode(p_nodeGUID);

	if (!node)
	{
		return snapshot;
	}

	snapshot.nodeGUID = node->guid;
	snapshot.actorProperties = node->actorProperties;
	snapshot.components = node->components;
	snapshot.behaviours = node->behaviours;

	return snapshot;
}

bool OvCore::SceneSystem::PrefabAsset::IsEmpty() const
{
	return m_nodes.empty();
}

bool OvCore::SceneSystem::PrefabAsset::Validate(std::vector<std::string>& p_errors, std::vector<std::string>& p_warnings) const
{
	if (m_nodes.empty())
	{
		p_errors.push_back("The prefab does not contain any node.");
		return false;
	}

	std::unordered_set<uint64_t> guids;

	for (const auto& node : m_nodes)
	{
		if (node.guid == 0)
		{
			p_errors.push_back("A prefab node has no GUID.");
		}
		else if (!guids.insert(node.guid).second)
		{
			p_errors.push_back("Duplicated prefab node GUID " + std::to_string(node.guid) + ".");
		}

		if (node.parentGUID != 0 && !m_index.contains(node.parentGUID))
		{
			p_errors.push_back("Node \"" + node.GetName() + "\" references a parent that is not part of the prefab.");
		}
	}

	/* Parent cycles */
	for (const auto& node : m_nodes)
	{
		std::unordered_set<uint64_t> visited;
		const PrefabNode* current = &node;

		while (current && current->parentGUID != 0)
		{
			if (!visited.insert(current->guid).second)
			{
				p_errors.push_back("The prefab hierarchy contains a cycle involving \"" + node.GetName() + "\".");
				break;
			}

			current = FindNode(current->parentGUID);
		}
	}

	if (!p_errors.empty())
	{
		return false;
	}

	if (GetRootNode() == nullptr)
	{
		p_errors.push_back("The prefab has no root node.");
		return false;
	}

	if (m_version > kFormatVersion)
	{
		p_warnings.push_back("The prefab was saved with a more recent version (" + std::to_string(m_version) + ").");
	}

	return true;
}

void OvCore::SceneSystem::PrefabAsset::RebuildHierarchy()
{
	for (auto& node : m_nodes)
	{
		node.children.clear();
	}

	for (const auto& node : m_nodes)
	{
		if (node.parentGUID == 0)
		{
			continue;
		}

		auto* parent = FindNode(node.parentGUID);

		if (parent)
		{
			parent->children.push_back(node.guid);
		}
	}

	m_rootGUID = 0;

	for (const auto& node : m_nodes)
	{
		if (node.parentGUID == 0)
		{
			m_rootGUID = node.guid;
			break;
		}
	}
}

void OvCore::SceneSystem::PrefabAsset::RebuildIndex()
{
	m_index.clear();

	for (size_t index = 0; index < m_nodes.size(); ++index)
	{
		m_index[m_nodes[index].guid] = index;
	}
}
