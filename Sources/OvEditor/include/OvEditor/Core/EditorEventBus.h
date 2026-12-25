/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <any>
#include <typeindex>
#include <unordered_map>
#include <utility>

#include <OvTools/Eventing/Event.h>

namespace OvEditor::Core
{
	/**
	* Typed publish/subscribe hub used to decouple the editor tools from each other.
	*
	* A tool never references another tool: it publishes an event, and every interested
	* party subscribes to it. New event types can be introduced by any tool without
	* touching the bus, which is what makes the editor extensible.
	*
	* Usage:
	*   bus.Get<SelectionChangedEvent>() += [](SelectionChangedEvent p_event) { ... };
	*   bus.Publish(SelectionChangedEvent{ actor });
	*/
	class EditorEventBus
	{
	public:
		/**
		* Returns the event channel of the given type (Created on first use)
		*/
		template<typename TEvent>
		OvTools::Eventing::Event<TEvent>& Get()
		{
			const auto key = std::type_index{ typeid(TEvent) };
			const auto found = m_channels.find(key);

			if (found == m_channels.end())
			{
				return std::any_cast<OvTools::Eventing::Event<TEvent>&>(
					m_channels.emplace(key, OvTools::Eventing::Event<TEvent>{}).first->second
				);
			}

			return std::any_cast<OvTools::Eventing::Event<TEvent>&>(found->second);
		}

		/**
		* Subscribes to the given event type and returns the listener id
		* @param p_callback
		*/
		template<typename TEvent>
		OvTools::Eventing::ListenerID Subscribe(typename OvTools::Eventing::Event<TEvent>::Callback p_callback)
		{
			return Get<TEvent>().AddListener(std::move(p_callback));
		}

		/**
		* Removes a listener from the given event type
		* @param p_listenerID
		*/
		template<typename TEvent>
		bool Unsubscribe(OvTools::Eventing::ListenerID p_listenerID)
		{
			return Get<TEvent>().RemoveListener(p_listenerID);
		}

		/**
		* Publishes an event to every listener
		* @param p_event
		*/
		template<typename TEvent>
		void Publish(TEvent p_event)
		{
			Get<TEvent>().Invoke(p_event);
		}

		/**
		* Removes every listener of every channel
		*/
		void Clear()
		{
			m_channels.clear();
		}

		/**
		* Returns the number of channels currently in use
		*/
		size_t GetChannelCount() const
		{
			return m_channels.size();
		}

	private:
		std::unordered_map<std::type_index, std::any> m_channels;
	};
}
