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
	Event<ArgTypes...>::Event(const Event& p_other) : m_availableListenerID(p_other.m_availableListenerID)
	{
		for (const auto& listener : p_other.m_callbacks)
			if (listener.active)
			{
				m_callbacks.push_back(listener);
				++m_listenerCount;
			}
	}

	template<class... ArgTypes>
	Event<ArgTypes...>::Event(Event&& p_other)
	{
		*this = std::move(p_other);
	}

	template<class... ArgTypes>
	Event<ArgTypes...>& Event<ArgTypes...>::operator=(Event&& p_other)
	{
		if (this == &p_other) return *this;
		if (m_dispatchDepth || p_other.m_dispatchDepth)
			throw std::logic_error("Cannot move a dispatching event");
		m_callbacks.clear();
		m_callbacks.splice(m_callbacks.end(), p_other.m_callbacks);
		m_listenerCount = std::exchange(p_other.m_listenerCount, 0);
		m_availableListenerID = p_other.m_availableListenerID;
		return *this;
	}

	template<class... ArgTypes>
	Event<ArgTypes...>& Event<ArgTypes...>::operator=(const Event& p_other)
	{
		if (this == &p_other) return *this;
		if (m_dispatchDepth) throw std::logic_error("Cannot assign to an event during dispatch");
		Event copy(p_other); // Make callback copying exception-safe.
		RemoveAllListeners();
		m_callbacks.splice(m_callbacks.end(), copy.m_callbacks);
		m_listenerCount = copy.m_listenerCount;
		m_availableListenerID = copy.m_availableListenerID;
		return *this;
	}

	template<class... ArgTypes>
	ListenerID Event<ArgTypes...>::AddListener(Callback p_callback)
	{
		const ListenerID id = m_availableListenerID;
		m_callbacks.push_back(Listener{id, std::move(p_callback), true});
		++m_availableListenerID;
		++m_listenerCount;
		return id;
	}

	template<class... ArgTypes>
	ListenerID Event<ArgTypes...>::operator+=(Callback p_callback)
	{
		return AddListener(std::move(p_callback));
	}

	template<class... ArgTypes>
	bool Event<ArgTypes...>::RemoveListener(ListenerID p_listenerID)
	{
		for (auto it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
			if (it->active && it->id == p_listenerID)
			{
				--m_listenerCount;
				if (m_dispatchDepth) it->active = false;
				else m_callbacks.erase(it);
				return true;
			}
		return false;
	}

	template<class... ArgTypes>
	bool Event<ArgTypes...>::operator-=(ListenerID p_listenerID)
	{
		return RemoveListener(p_listenerID);
	}

	template<class... ArgTypes>
	void Event<ArgTypes...>::RemoveAllListeners()
	{
		if (m_dispatchDepth)
			for (auto& listener : m_callbacks) listener.active = false;
		else
			m_callbacks.clear();
		m_listenerCount = 0;
	}

	template<class... ArgTypes>
	uint64_t Event<ArgTypes...>::GetListenerCount()
	{
		return m_listenerCount;
	}

	template<class... ArgTypes>
	uint64_t Event<ArgTypes...>::GetListenerCount() const
	{
		return m_listenerCount;
	}

	template<class... ArgTypes>
	void Event<ArgTypes...>::FinishInvoke()
	{
		if (--m_dispatchDepth == 0 && m_callbacks.size() != m_listenerCount)
			m_callbacks.remove_if([](const Listener& listener) { return !listener.active; });
	}

	template<class... ArgTypes>
	void Event<ArgTypes...>::Invoke(ArgTypes... p_args)
	{
		if (m_callbacks.empty()) return;
		++m_dispatchDepth;
		const Listener* last = &m_callbacks.back();
		try
		{
			for (auto it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
			{
				const bool isLast = &*it == last;
				if (it->active) it->callback(p_args...);
				if (isLast) break;
			}
		}
		catch (...)
		{
			FinishInvoke();
			throw;
		}
		FinishInvoke();
	}
}
