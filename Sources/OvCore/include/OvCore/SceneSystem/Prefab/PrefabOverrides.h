/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <OvCore/ECS/PrefabOverride.h>
#include <OvCore/SceneSystem/Prefab/PrefabNode.h>

namespace OvCore::SceneSystem
{
	/**
	* Ordered set of overrides applied on top of a prefab node.
	*
	* The class is the working horse of prefab edition:
	* - Compute() derives the overrides by comparing the prefab asset with a live instance
	* - Apply() rebuilds the effective content of an instance from the asset and the overrides
	* - Remove/Revert allows to restore any property to the value stored in the prefab
	*/
	class PrefabOverrides
	{
	public:
		using Override = OvCore::ECS::PrefabOverride;
		using Container = std::vector<Override>;

		/**
		* Creates an empty override set
		*/
		PrefabOverrides() = default;

		/**
		* Creates an override set from an existing list
		* @param p_overrides
		*/
		explicit PrefabOverrides(Container p_overrides);

		/**
		* Adds (or replaces) an override
		* @param p_override
		*/
		void Add(const Override& p_override);

		/**
		* Removes the override targeting the given property
		* @param p_nodeGUID
		* @param p_target
		* @param p_propertyPath
		*/
		bool Remove(uint64_t p_nodeGUID, const std::string& p_target, const std::string& p_propertyPath);

		/**
		* Removes every override of the given node
		* @param p_nodeGUID
		*/
		void RemoveNode(uint64_t p_nodeGUID);

		/**
		* Removes every override
		*/
		void Clear();

		/**
		* Returns the number of overrides
		*/
		size_t GetOverrideCount() const;

		/**
		* Returns true if the set is empty
		*/
		bool IsEmpty() const;

		/**
		* Returns true if the given node has at least one override
		* @param p_nodeGUID
		*/
		bool HasOverrides(uint64_t p_nodeGUID) const;

		/**
		* Returns true if the given property is overridden
		* @param p_nodeGUID
		* @param p_target
		* @param p_propertyPath
		*/
		bool HasOverride(uint64_t p_nodeGUID, const std::string& p_target, const std::string& p_propertyPath) const;

		/**
		* Returns every override of the given node
		* @param p_nodeGUID
		*/
		std::vector<Override> GetOverrides(uint64_t p_nodeGUID) const;

		/**
		* Returns every override
		*/
		const Container& GetOverrides() const;

		/**
		* Computes the overrides required to turn the base snapshot into the instance snapshot
		* @param p_base
		* @param p_instance
		*/
		static PrefabOverrides Compute(const PrefabNodeSnapshot& p_base, const PrefabNodeSnapshot& p_instance);

		/**
		* Computes the difference between two property maps
		* @param p_base
		* @param p_instance
		* @param p_nodeGUID
		* @param p_target
		* @param p_out
		*/
		static void ComputePropertyDiff(
			const PrefabPropertyMap& p_base,
			const PrefabPropertyMap& p_instance,
			uint64_t p_nodeGUID,
			const std::string& p_target,
			Container& p_out
		);

		/**
		* Applies the override set on the given base snapshot and returns the effective snapshot
		* @param p_base
		*/
		PrefabNodeSnapshot Apply(const PrefabNodeSnapshot& p_base) const;

		/**
		* Applies the override set on the given prefab node
		* @param p_base
		*/
		PrefabNodeSnapshot Apply(const PrefabNode& p_base) const;

		/**
		* Reverts the override set of the given node (Equivalent to applying an empty set)
		* @param p_base
		*/
		PrefabNodeSnapshot Revert(const PrefabNode& p_base) const;

	private:
		Container m_overrides;
	};
}
