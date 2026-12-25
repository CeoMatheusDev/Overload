/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <array>

#include <tinyxml2.h>

#include <OvCore/ECS/PrefabOverride.h>
#include <OvCore/Helpers/XmlUtils.h>

namespace
{
	constexpr std::array<std::string_view, 3> kOverrideTypeNames = { "Modified", "Added", "Removed" };
}

std::string_view OvCore::ECS::GetPrefabOverrideTypeName(EPrefabOverrideType p_type)
{
	const auto index = static_cast<size_t>(p_type);
	return index < kOverrideTypeNames.size() ? kOverrideTypeNames[index] : "Modified";
}

OvCore::ECS::EPrefabOverrideType OvCore::ECS::GetPrefabOverrideTypeFromName(std::string_view p_name)
{
	for (size_t index = 0; index < kOverrideTypeNames.size(); ++index)
	{
		if (kOverrideTypeNames[index] == p_name)
		{
			return static_cast<EPrefabOverrideType>(index);
		}
	}

	return EPrefabOverrideType::MODIFIED;
}

bool OvCore::ECS::TargetsSameProperty(const PrefabOverride& p_lhs, const PrefabOverride& p_rhs)
{
	return	p_lhs.nodeGUID == p_rhs.nodeGUID &&
			p_lhs.target == p_rhs.target &&
			p_lhs.propertyPath == p_rhs.propertyPath;
}

void OvCore::ECS::SerializePrefabOverrides(
	const std::vector<PrefabOverride>& p_overrides,
	tinyxml2::XMLDocument& p_doc,
	tinyxml2::XMLNode& p_parent,
	bool p_force
)
{
	if (p_overrides.empty() && !p_force)
	{
		return;
	}

	auto* overridesNode = p_doc.NewElement("prefab_overrides");
	overridesNode->SetAttribute("version", 1u);
	p_parent.InsertEndChild(overridesNode);

	for (const auto& override : p_overrides)
	{
		auto* overrideNode = p_doc.NewElement("override");
		Helpers::XmlUtils::WriteUInt64(*overrideNode, "node", override.nodeGUID);
		overrideNode->SetAttribute("target", override.target.c_str());
		overrideNode->SetAttribute("path", override.propertyPath.c_str());
		overrideNode->SetAttribute("value", override.value.c_str());
		overrideNode->SetAttribute("type", std::string{ GetPrefabOverrideTypeName(override.type) }.c_str());
		overridesNode->InsertEndChild(overrideNode);
	}
}

std::vector<OvCore::ECS::PrefabOverride> OvCore::ECS::DeserializePrefabOverrides(
	const tinyxml2::XMLNode& p_parent,
	bool* p_wasPresent
)
{
	std::vector<PrefabOverride> overrides;

	const auto* overridesNode = p_parent.FirstChildElement("prefab_overrides");

	if (p_wasPresent)
	{
		*p_wasPresent = overridesNode != nullptr;
	}

	if (!overridesNode)
	{
		return overrides;
	}

	for (const auto* overrideNode = overridesNode->FirstChildElement("override");
		overrideNode;
		overrideNode = overrideNode->NextSiblingElement("override"))
	{
		PrefabOverride override;

		if (!Helpers::XmlUtils::ReadUInt64(*overrideNode, "node", override.nodeGUID) || override.nodeGUID == 0)
		{
			continue;
		}

		override.target = Helpers::XmlUtils::ReadString(*overrideNode, "target");
		override.propertyPath = Helpers::XmlUtils::ReadString(*overrideNode, "path");
		override.value = Helpers::XmlUtils::ReadString(*overrideNode, "value");
		override.type = GetPrefabOverrideTypeFromName(Helpers::XmlUtils::ReadString(*overrideNode, "type", "Modified"));

		overrides.push_back(std::move(override));
	}

	return overrides;
}
