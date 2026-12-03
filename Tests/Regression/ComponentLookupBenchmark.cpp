// Isolated comparison of the previous and current component lookup algorithms.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

struct Component { virtual ~Component() = default; };
struct Other : Component {};
struct Target : Component {};
using Components = std::vector<std::shared_ptr<Component>>;

#if defined(__GNUC__) || defined(__clang__)
#define NOINLINE __attribute__((noinline))
#else
#define NOINLINE
#endif
NOINLINE Target* previous(const Components& components)
{
    for (const auto& component : components)
    {
        auto result = std::dynamic_pointer_cast<Target>(component);
        if (result) return result.get();
    }
    return nullptr;
}
NOINLINE Target* current(const Components& components)
{
    for (const auto& component : components)
        if (auto* result = dynamic_cast<Target*>(component.get())) return result;
    return nullptr;
}

int main()
{
    Components components;
    for (int i = 0; i < 7; ++i) components.push_back(std::make_shared<Other>());
    components.push_back(std::make_shared<Target>());
    constexpr int iterations = 1000000;
    std::uintptr_t sum = 0;
    auto measure = [&](auto lookup) {
        auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < iterations; ++i) sum += reinterpret_cast<std::uintptr_t>(lookup(components));
        return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count() / iterations;
    };
    std::vector<double> oldTimes, newTimes;
    for (int run = 0; run < 7; ++run)
    {
        if (run % 2) { newTimes.push_back(measure(current)); oldTimes.push_back(measure(previous)); }
        else { oldTimes.push_back(measure(previous)); newTimes.push_back(measure(current)); }
    }
    std::sort(oldTimes.begin(), oldTimes.end());
    std::sort(newTimes.begin(), newTimes.end());
    std::cout << "median ns/lookup, 8 components (last matches): previous=" << oldTimes[3]
              << " current=" << newTimes[3] << " checksum=" << sum << '\n';
}
