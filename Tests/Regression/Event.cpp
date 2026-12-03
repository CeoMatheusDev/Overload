#include <OvTools/Eventing/Event.h>
#include <cassert>
#include <stdexcept>
#include <vector>

using OvTools::Eventing::Event;
using OvTools::Eventing::ListenerID;

int main()
{
    Event<int&> event;
    std::vector<int> calls;
    ListenerID second = 0;
    event.AddListener([&](int& value) {
        calls.push_back(1);
        ++value;
        assert(event.RemoveListener(second));
        event.AddListener([&](int&) { calls.push_back(3); });
    });
    second = event.AddListener([&](int&) { calls.push_back(2); });
    int value = 0;
    event.Invoke(value);
    assert(value == 1 && (calls == std::vector<int>{1}) && event.GetListenerCount() == 2);
    event.RemoveAllListeners();
    calls.clear();

    Event<> recursive;
    bool nested = false;
    ListenerID self = 0;
    self = recursive.AddListener([&] {
        calls.push_back(1);
        assert(recursive.RemoveListener(self));
        recursive.AddListener([&] { calls.push_back(3); });
        if (!nested) { nested = true; recursive.Invoke(); }
    });
    recursive.AddListener([&] { calls.push_back(2); });
    recursive.Invoke();
    assert((calls == std::vector<int>{1, 2, 3, 2}));
    assert(recursive.GetListenerCount() == 2);

    Event<> clear;
    clear.AddListener([&] { clear.RemoveAllListeners(); clear.AddListener([&] { ++value; }); });
    clear.AddListener([&] { assert(false); });
    clear.Invoke();
    assert(clear.GetListenerCount() == 1);
    clear.Invoke();
    assert(value == 2);

    Event<> throwing;
    auto id = throwing.AddListener([&] { throwing.RemoveAllListeners(); throw std::runtime_error("test"); });
    try { throwing.Invoke(); assert(false); } catch (const std::runtime_error&) {}
    assert(!throwing.RemoveListener(id) && throwing.GetListenerCount() == 0);
    throwing.AddListener([&] { ++value; });
    throwing.Invoke();
    assert(value == 3);

    auto copy = recursive;
    assert(copy.GetListenerCount() == recursive.GetListenerCount());
    Event<> target;
    target = copy;
    assert(target.GetListenerCount() == 2);
    Event<> moved(std::move(target));
    assert(moved.GetListenerCount() == 2 && target.GetListenerCount() == 0);
    target = std::move(moved);
    assert(target.GetListenerCount() == 2 && moved.GetListenerCount() == 0);
    Event<> assigning;
    assigning.AddListener([&] {
        try { assigning = target; assert(false); } catch (const std::logic_error&) {}
        try { Event<> movedDuringDispatch(std::move(assigning)); assert(false); } catch (const std::logic_error&) {}
    });
    assigning.Invoke();
    assert(assigning.GetListenerCount() == 1);
}
