/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <array>
#include <string_view>

#include <OvCore/SceneSystem/Prefab/PrefabNode.h>

namespace
{
	constexpr std::string_view kComponentPrefix = "C:";
	constexpr std::string_view kBehaviourPrefix = "B:";

	constexpr std::array<std::string_view, 6> kIdentityProperties = {
		"guid", "id", "parent", "components", "behaviours", "prefab_node_guid"
	};
}

std::string OvCore::SceneSystem::MakePrefabTarget(EPrefabTargetKind p_kind, const std::string& p_name)
{
	switch (p_kind)
	{
	case EPrefabTargetKind::COMPONENT:
		return std::string{ kComponentPrefix } + p_name;
	case EPrefabTargetKind::BEHAVIOUR:
		return std::string{ kBehaviourPrefix } + p_name;
	default:
		return {};
	}
}

OvCore::SceneSystem::EPrefabTargetKind OvCore::SceneSystem::ParsePrefabTarget(const std::string& p_target, std::string& p_name)
{
	if (p_target.starts_with(kComponentPrefix))
	{
		p_name = p_target.substr(kComponentPrefix.size());
		return EPrefabTargetKind::COMPONENT;
	}

	if (p_target.starts_with(kBehaviourPrefix))
	{
		p_name = p_target.substr(kBehaviourPrefix.size());
		return EPrefabTargetKind::BEHAVIOUR;
	}

	p_name.clear();
	return EPrefabTargetKind::ACTOR;
}

std::string OvCore::SceneSystem::PrefabNode::GetName() const
{
	const auto found = actorProperties.find("name");
	return found != actorProperties.end() ? found->second : std::string{};
}

bool OvCore::SceneSystem::PrefabNode::IsNestedPrefab() const
{
	return !prefabSource.empty();
}

bool OvCore::SceneSystem::IsPrefabIdentityProperty(const std::string& p_path)
{
	for (const auto& identityProperty : kIdentityProperties)
	{
		if (p_path == identityProperty || p_path.starts_with(std::string{ identityProperty } + ".") || p_path.starts_with("@" + std::string{ identityProperty }))
		{
			return true;
		}
	}

	return false;
}
