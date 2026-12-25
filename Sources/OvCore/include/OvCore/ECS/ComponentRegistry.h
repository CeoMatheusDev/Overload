/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace OvCore::ECS
{
	class Actor;

	namespace Components
	{
		class AComponent;
	}

	/**
	* Central registry of every component type the engine knows about.
	*
	* The registry removes the need for hardcoded type comparisons when deserializing an actor:
	* any component type can be registered once (at startup, or by a plugin) and will then be
	* creatable from its serialized name, listed in editor menus and validated on load.
	*/
	class ComponentRegistry
	{
	public:
		/** Creates a component of a given type for the given actor */
		using Factory = std::function<Components::AComponent*(Actor&)>;

		/** Description of a registered component type */
		struct Entry
		{
			std::string typeName;
			std::string displayName;
			Factory factory;
			int priority = 100;
		};

		/** Name of the registry, used for logging */
		static constexpr std::string_view kRegistryName = "ComponentRegistry";

		ComponentRegistry() = delete;

		/**
		* Registers a component type
		* @param p_typeName (Serialized name, must match ComponentTraits<T>::Name)
		* @param p_displayName (Human readable name)
		* @param p_factory
		* @param p_priority (Lower values are listed first)
		*/
		static void Register(
			const std::string& p_typeName,
			const std::string& p_displayName,
			Factory p_factory,
			int p_priority = 100
		);

		/**
		* Removes a component type from the registry
		* @param p_typeName
		*/
		static bool Unregister(const std::string& p_typeName);

		/**
		* Returns true if the given component type is registered
		* @param p_typeName
		*/
		static bool IsRegistered(const std::string& p_typeName);

		/**
		* Returns the entry of the given component type (Or nullptr if not registered)
		* @param p_typeName
		*/
		static const Entry* GetEntry(const std::string& p_typeName);

		/**
		* Returns every registered component type, sorted by priority then by name
		*/
		static std::vector<Entry> GetEntries();

		/**
		* Creates a component of the given type for the given actor (Returns nullptr on failure)
		* @param p_typeName
		* @param p_owner
		*/
		static Components::AComponent* Create(const std::string& p_typeName, Actor& p_owner);

		/**
		* Registers the components shipped with the engine. Safe to call multiple times.
		*/
		static void RegisterBuiltinComponents();

		/**
		* Returns true if the builtin components have already been registered
		*/
		static bool AreBuiltinComponentsRegistered();
	};
}
