/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <functional>
#include <list>
#include <stdexcept>
#include <utility>

namespace OvTools::Eventing
{
	using ListenerID = uint64_t;

	/**
	* A single-threaded event. Listeners run in registration order.
	* Listeners added during an invocation run on the next invocation; listeners
	* removed before their turn are skipped. Nested invocations are supported.
	* The Event itself must outlive every invocation and must not be moved or
	* destroyed while one of its callbacks is running. Assignment to a dispatching
	* event or moving from one throws std::logic_error.
	*/
	template<class... ArgTypes>
	class Event
	{
	public:
		using Callback = std::function<void(ArgTypes...)>;

		Event() = default;
		Event(const Event& p_other);
		Event(Event&& p_other);
		Event& operator=(const Event& p_other);
		Event& operator=(Event&& p_other);

		ListenerID AddListener(Callback p_callback);
		ListenerID operator+=(Callback p_callback);
		bool RemoveListener(ListenerID p_listenerID);
		bool operator-=(ListenerID p_listenerID);
		void RemoveAllListeners();
		uint64_t GetListenerCount();
		uint64_t GetListenerCount() const;
		void Invoke(ArgTypes... p_args);

	private:
		struct Listener
		{
			ListenerID id;
			Callback callback;
			bool active = true;
		};
		void FinishInvoke();

		std::list<Listener> m_callbacks;
		ListenerID m_availableListenerID = 0;
		uint64_t m_listenerCount = 0;
		uint32_t m_dispatchDepth = 0;
	};
}

#include "OvTools/Eventing/Event.inl"
