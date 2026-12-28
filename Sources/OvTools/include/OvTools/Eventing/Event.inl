/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include "OvTools/Eventing/Event.h"

namespace OvTools::Eventing
{
	template<class... ArgTypes>
	ListenerID Event<ArgTypes...>::AddListener(Callback p_callback)
	{
		ListenerID listenerID = m_availableListenerID++;
		m_callbacks.emplace(listenerID, p_callback);
		return listenerID;
	}

	template<class... ArgTypes>
	ListenerID Event<ArgTypes...>::operator+=(Callback p_callback)
	{
		return AddListener(p_callback);
	}

	template<class... ArgTypes>
	bool Event<ArgTypes...>::RemoveListener(ListenerID p_listenerID)
	{
		return m_callbacks.erase(p_listenerID) != 0;
	}

	template<class... ArgTypes>
	bool Event<ArgTypes...>::operator-=(ListenerID p_listenerID)
	{
		return RemoveListener(p_listenerID);
	}

	template<class... ArgTypes>
	void Event<ArgTypes...>::RemoveAllListeners()
	{
		m_callbacks.clear();
	}

	template<class... ArgTypes>
	uint64_t Event<ArgTypes...>::GetListenerCount()
	{
		return m_callbacks.size();
	}

	template<class... ArgTypes>
	void Event<ArgTypes...>::Invoke(ArgTypes... p_args)
	{
		/* Invoke from a snapshot of the callbacks: handlers may add/remove
		 * listeners, or even destroy the object owning this event (a common
		 * physics pattern: removing a body on collision), which would
		 * otherwise corrupt the iteration. Listeners removed during the
		 * invocation are still called for this round (snapshot semantics). */
		std::vector<Callback> callbacks;
		callbacks.reserve(m_callbacks.size());

		for (auto const& [key, value] : m_callbacks)
			callbacks.push_back(value);

		for (auto& callback : callbacks)
			callback(p_args...);
	}
}