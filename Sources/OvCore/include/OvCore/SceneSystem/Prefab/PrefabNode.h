/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include <OvCore/SceneSystem/Prefab/PrefabPropertyMap.h>

namespace OvCore::SceneSystem
{
	/**
	* Identifies what a prefab override targets.
	*/
	enum class EPrefabTargetKind : int
	{
		ACTOR = 0,
		COMPONENT,
		BEHAVIOUR
	};

	/**
	* Returns the serialized form of a prefab target ("", "C:Transform", "B:MyScript")
	* @param p_kind
	* @param p_name
	*/
	std::string MakePrefabTarget(EPrefabTargetKind p_kind, const std::string& p_name);

	/**
	* Parses a serialized prefab target
	* @param p_target
	* @param p_name (Output: component or behaviour name)
	*/
	EPrefabTargetKind ParsePrefabTarget(const std::string& p_target, std::string& p_name);

	/**
	* A single node of a prefab asset (Equivalent to one actor of the prefab hierarchy).
	*/
	struct PrefabNode
	{
		/** Stable identifier of the node inside its prefab */
		uint64_t guid = 0;

		/** GUID of the parent node (0 for a root node) */
		uint64_t parentGUID = 0;

		/** Prefab source of this node when it is a nested prefab instance (Empty otherwise) */
		std::string prefabSource;

		/** Actor level properties (name, tag, active...) */
		PrefabPropertyMap actorProperties;

		/** Serialized data of every component, indexed by component type name */
		std::map<std::string, PrefabPropertyMap> components;

		/** Serialized data of every behaviour, indexed by behaviour name */
		std::map<std::string, PrefabPropertyMap> behaviours;

		/** GUIDs of the children, in hierarchy order */
		std::vector<uint64_t> children;

		/**
		* Returns the name of the node
		*/
		std::string GetName() const;

		/**
		* Returns true if the node is a nested prefab instance
		*/
		bool IsNestedPrefab() const;
	};

	/**
	* Point in time copy of a prefab node, used to compute overrides between
	* the prefab asset and a live instance.
	*/
	struct PrefabNodeSnapshot
	{
		uint64_t nodeGUID = 0;
		PrefabPropertyMap actorProperties;
		std::map<std::string, PrefabPropertyMap> components;
		std::map<std::string, PrefabPropertyMap> behaviours;
	};

	/**
	* Actor level attributes that never participate in property comparison
	* (They describe the identity/location of the node, not its content)
	*/
	bool IsPrefabIdentityProperty(const std::string& p_path);
}
