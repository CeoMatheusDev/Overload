/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <set>

#include <OvCore/SceneSystem/Prefab/PrefabOverrides.h>

namespace
{
	using namespace OvCore::SceneSystem;
	using OvCore::ECS::EPrefabOverrideType;
	using OvCore::ECS::PrefabOverride;

	template<typename TMap>
	void ApplyMapOverride(
		TMap& p_target,
		const PrefabOverride& p_override,
		const std::string& p_targetName
	)
	{
		if (p_override.propertyPath.empty())
		{
			if (p_override.type == EPrefabOverrideType::REMOVED)
			{
				p_target.erase(p_targetName);
			}
			else if (p_override.type == EPrefabOverrideType::ADDED)
			{
				p_target.try_emplace(p_targetName);
			}

			return;
		}

		auto& properties = p_target[p_targetName];

		if (p_override.type == EPrefabOverrideType::REMOVED)
		{
			properties.erase(p_override.propertyPath);
		}
		else
		{
			properties[p_override.propertyPath] = p_override.value;
		}
	}

	template<typename TMap>
	void ComputeMapDiff(
		const TMap& p_base,
		const TMap& p_instance,
		uint64_t p_nodeGUID,
		EPrefabTargetKind p_kind,
		std::vector<PrefabOverride>& p_out
	)
	{
		for (const auto& [name, baseProperties] : p_base)
		{
			const auto found = p_instance.find(name);

			if (found == p_instance.end())
			{
				p_out.push_back(PrefabOverride{
					p_nodeGUID,
					MakePrefabTarget(p_kind, name),
					{},
					{},
					EPrefabOverrideType::REMOVED
				});

				continue;
			}

			PrefabOverrides::ComputePropertyDiff(
				baseProperties,
				found->second,
				p_nodeGUID,
				MakePrefabTarget(p_kind, name),
				p_out
			);
		}

		for (const auto& [name, instanceProperties] : p_instance)
		{
			static_cast<void>(instanceProperties);

			if (!p_base.contains(name))
			{
				p_out.push_back(PrefabOverride{
					p_nodeGUID,
					MakePrefabTarget(p_kind, name),
					{},
					{},
					EPrefabOverrideType::ADDED
				});
			}
		}
	}
}

OvCore::SceneSystem::PrefabOverrides::PrefabOverrides(Container p_overrides) :
	m_overrides{ std::move(p_overrides) }
{
}

void OvCore::SceneSystem::PrefabOverrides::Add(const Override& p_override)
{
	for (auto& existing : m_overrides)
	{
		if (OvCore::ECS::TargetsSameProperty(existing, p_override))
		{
			existing.value = p_override.value;
			existing.type = p_override.type;
			return;
		}
	}

	m_overrides.push_back(p_override);
}

bool OvCore::SceneSystem::PrefabOverrides::Remove(
	uint64_t p_nodeGUID,
	const std::string& p_target,
	const std::string& p_propertyPath
)
{
	const auto previousSize = m_overrides.size();

	m_overrides.erase(
		std::remove_if(m_overrides.begin(), m_overrides.end(), [&](const Override& p_override)
		{
			return	p_override.nodeGUID == p_nodeGUID &&
					p_override.target == p_target &&
					p_override.propertyPath == p_propertyPath;
		}),
		m_overrides.end()
	);

	return m_overrides.size() != previousSize;
}

void OvCore::SceneSystem::PrefabOverrides::RemoveNode(uint64_t p_nodeGUID)
{
	m_overrides.erase(
		std::remove_if(m_overrides.begin(), m_overrides.end(), [p_nodeGUID](const Override& p_override)
		{
			return p_override.nodeGUID == p_nodeGUID;
		}),
		m_overrides.end()
	);
}

void OvCore::SceneSystem::PrefabOverrides::Clear()
{
	m_overrides.clear();
}

size_t OvCore::SceneSystem::PrefabOverrides::GetOverrideCount() const
{
	return m_overrides.size();
}

bool OvCore::SceneSystem::PrefabOverrides::IsEmpty() const
{
	return m_overrides.empty();
}

bool OvCore::SceneSystem::PrefabOverrides::HasOverrides(uint64_t p_nodeGUID) const
{
	return std::any_of(m_overrides.begin(), m_overrides.end(), [p_nodeGUID](const Override& p_override)
	{
		return p_override.nodeGUID == p_nodeGUID;
	});
}

bool OvCore::SceneSystem::PrefabOverrides::HasOverride(
	uint64_t p_nodeGUID,
	const std::string& p_target,
	const std::string& p_propertyPath
) const
{
	return std::any_of(m_overrides.begin(), m_overrides.end(), [&](const Override& p_override)
	{
		return	p_override.nodeGUID == p_nodeGUID &&
				p_override.target == p_target &&
				p_override.propertyPath == p_propertyPath;
	});
}

std::vector<OvCore::SceneSystem::PrefabOverrides::Override> OvCore::SceneSystem::PrefabOverrides::GetOverrides(
	uint64_t p_nodeGUID
) const
{
	std::vector<Override> result;

	for (const auto& override : m_overrides)
	{
		if (override.nodeGUID == p_nodeGUID)
		{
			result.push_back(override);
		}
	}

	return result;
}

const OvCore::SceneSystem::PrefabOverrides::Container& OvCore::SceneSystem::PrefabOverrides::GetOverrides() const
{
	return m_overrides;
}

OvCore::SceneSystem::PrefabOverrides OvCore::SceneSystem::PrefabOverrides::Compute(
	const PrefabNodeSnapshot& p_base,
	const PrefabNodeSnapshot& p_instance
)
{
	PrefabOverrides overrides;

	Container computed;

	ComputePropertyDiff(p_base.actorProperties, p_instance.actorProperties, p_base.nodeGUID, {}, computed);
	ComputeMapDiff(p_base.components, p_instance.components, p_base.nodeGUID, EPrefabTargetKind::COMPONENT, computed);
	ComputeMapDiff(p_base.behaviours, p_instance.behaviours, p_base.nodeGUID, EPrefabTargetKind::BEHAVIOUR, computed);

	for (const auto& override : computed)
	{
		overrides.Add(override);
	}

	return overrides;
}

void OvCore::SceneSystem::PrefabOverrides::ComputePropertyDiff(
	const PrefabPropertyMap& p_base,
	const PrefabPropertyMap& p_instance,
	uint64_t p_nodeGUID,
	const std::string& p_target,
	Container& p_out
)
{
	std::set<std::string> paths;

	for (const auto& [path, value] : p_base)
	{
		static_cast<void>(value);
		paths.insert(path);
	}

	for (const auto& [path, value] : p_instance)
	{
		static_cast<void>(value);
		paths.insert(path);
	}

	for (const auto& path : paths)
	{
		const auto baseProperty = p_base.find(path);
		const auto instanceProperty = p_instance.find(path);

		if (baseProperty == p_base.end() && instanceProperty != p_instance.end())
		{
			p_out.push_back(PrefabOverride{ p_nodeGUID, p_target, path, instanceProperty->second, EPrefabOverrideType::ADDED });
		}
		else if (baseProperty != p_base.end() && instanceProperty == p_instance.end())
		{
			p_out.push_back(PrefabOverride{ p_nodeGUID, p_target, path, {}, EPrefabOverrideType::REMOVED });
		}
		else if (baseProperty->second != instanceProperty->second)
		{
			p_out.push_back(PrefabOverride{ p_nodeGUID, p_target, path, instanceProperty->second, EPrefabOverrideType::MODIFIED });
		}
	}
}

OvCore::SceneSystem::PrefabNodeSnapshot OvCore::SceneSystem::PrefabOverrides::Apply(
	const PrefabNodeSnapshot& p_base
) const
{
	PrefabNodeSnapshot result = p_base;

	for (const auto& override : m_overrides)
	{
		if (override.nodeGUID != 0 && p_base.nodeGUID != 0 && override.nodeGUID != p_base.nodeGUID)
		{
			continue;
		}

		std::string targetName;
		const auto targetKind = ParsePrefabTarget(override.target, targetName);

		switch (targetKind)
		{
		case EPrefabTargetKind::ACTOR:
			if (override.type == EPrefabOverrideType::REMOVED)
			{
				result.actorProperties.erase(override.propertyPath);
			}
			else
			{
				result.actorProperties[override.propertyPath] = override.value;
			}
			break;

		case EPrefabTargetKind::COMPONENT:
			ApplyMapOverride(result.components, override, targetName);
			break;

		case EPrefabTargetKind::BEHAVIOUR:
			ApplyMapOverride(result.behaviours, override, targetName);
			break;
		}
	}

	return result;
}

OvCore::SceneSystem::PrefabNodeSnapshot OvCore::SceneSystem::PrefabOverrides::Apply(const PrefabNode& p_base) const
{
	PrefabNodeSnapshot snapshot;
	snapshot.nodeGUID = p_base.guid;
	snapshot.actorProperties = p_base.actorProperties;
	snapshot.components = p_base.components;
	snapshot.behaviours = p_base.behaviours;

	return Apply(snapshot);
}

OvCore::SceneSystem::PrefabNodeSnapshot OvCore::SceneSystem::PrefabOverrides::Revert(const PrefabNode& p_base) const
{
	PrefabNodeSnapshot snapshot;
	snapshot.nodeGUID = p_base.guid;
	snapshot.actorProperties = p_base.actorProperties;
	snapshot.components = p_base.components;
	snapshot.behaviours = p_base.behaviours;

	return snapshot;
}
