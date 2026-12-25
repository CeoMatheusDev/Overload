/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace tinyxml2
{
	class XMLDocument;
	class XMLNode;
}

namespace OvCore::ECS
{
	/**
	* Defines how an override alters the prefab value it targets.
	*/
	enum class EPrefabOverrideType : int
	{
		MODIFIED = 0,
		ADDED,
		REMOVED
	};

	/**
	* A single modification applied to a prefab instance.
	*
	* Overrides are stored on the instance (in the scene file), which allows a prefab asset
	* to evolve without destroying the tweaks made on its instances: applying prefab changes
	* only updates the properties that are not overridden.
	*/
	struct PrefabOverride
	{
		/** GUID of the prefab node the override applies to */
		uint64_t nodeGUID = 0;

		/** Target of the override: "" for the actor itself, "C:Type" for a component, "B:Name" for a behaviour */
		std::string target;

		/** Property path inside the target (Empty when the whole target is added or removed) */
		std::string propertyPath;

		/** Serialized value of the property */
		std::string value;

		/** How the override alters the prefab */
		EPrefabOverrideType type = EPrefabOverrideType::MODIFIED;
	};

	/**
	* Returns the canonical name of an override type
	* @param p_type
	*/
	std::string_view GetPrefabOverrideTypeName(EPrefabOverrideType p_type);

	/**
	* Returns the override type matching the given canonical name
	* @param p_name
	*/
	EPrefabOverrideType GetPrefabOverrideTypeFromName(std::string_view p_name);

	/**
	* Returns true if two overrides target the same property
	* @param p_lhs
	* @param p_rhs
	*/
	bool TargetsSameProperty(const PrefabOverride& p_lhs, const PrefabOverride& p_rhs);

	/**
	* Writes the given overrides inside a <prefab_overrides> node attached to the given parent
	* @param p_overrides
	* @param p_doc
	* @param p_parent
	* @param p_force (Always write the node, even when there is no override. Used to mark instances as override-aware)
	*/
	void SerializePrefabOverrides(
		const std::vector<PrefabOverride>& p_overrides,
		tinyxml2::XMLDocument& p_doc,
		tinyxml2::XMLNode& p_parent,
		bool p_force = false
	);

	/**
	* Reads the overrides stored in the <prefab_overrides> node of the given parent
	* @param p_parent
	* @param p_wasPresent (Optional: set to true when the node exists, even if it holds no override)
	*/
	std::vector<PrefabOverride> DeserializePrefabOverrides(const tinyxml2::XMLNode& p_parent, bool* p_wasPresent = nullptr);
}
