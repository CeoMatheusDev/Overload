/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include "OvCore/ECS/Actor.h"
#include <utility>

namespace OvCore::ECS
{
	template<typename T, typename ...Args>
	inline T& OvCore::ECS::Actor::AddComponent(Args&& ...p_args)
	{
		static_assert(std::is_base_of<Components::AComponent, T>::value, "T should derive from AComponent");

		if (auto found = GetComponent<T>(); !found)
		{
			auto component = std::make_shared<T>(*this, std::forward<Args>(p_args)...);
			T& instance = *component;
			m_components.push_back(std::move(component));
			ComponentAddedEvent.Invoke(instance);
			if (m_playing && !m_sleeping && IsActive())
			{
				static_cast<OvCore::ECS::Components::AComponent&>(instance).OnAwake();
				static_cast<OvCore::ECS::Components::AComponent&>(instance).OnEnable();
				static_cast<OvCore::ECS::Components::AComponent&>(instance).OnStart();
			}
			return instance;
		}
		else
		{
			return *found;
		}
	}

	template<typename T>
	inline bool OvCore::ECS::Actor::RemoveComponent()
	{
		static_assert(std::is_base_of<Components::AComponent, T>::value, "T should derive from AComponent");
		static_assert(!std::is_same<Components::CTransform, T>::value, "You can't remove a CTransform from an actor");

		std::shared_ptr<T> result(nullptr);

		for (auto it = m_components.begin(); it != m_components.end(); ++it)
		{
			result = std::dynamic_pointer_cast<T>(*it);
			if (result)
			{
				ComponentRemovedEvent.Invoke(*result.get());
				m_components.erase(it);
				return true;
			}
		}

		return false;
	}

	template<typename T>
	inline T* Actor::GetComponent() const
	{
		static_assert(std::is_base_of<Components::AComponent, T>::value, "T should derive from AComponent");

		for (const auto& component : m_components)
		{
			if (auto* result = dynamic_cast<T*>(component.get()))
				return result;
		}

		return nullptr;
	}
}
