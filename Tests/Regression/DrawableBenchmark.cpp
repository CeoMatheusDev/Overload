#include <OvRendering/Entities/Drawable.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <utility>
#include <vector>

// Reproduce the two descriptor-bearing copies in ParseScene and FilterDrawables.
// No GPU, materials, or scene traversal are included in these timings.
struct SceneDescriptor { uint64_t id; float bounds[4]; };
struct EngineDescriptor { float matrix[32]; };
using Drawable = OvRendering::Entities::Drawable;

static uint64_t run(bool useMoves)
{
    std::vector<Drawable> parsed;
    parsed.reserve(2048);
    for (uint64_t i = 0; i < 2048; ++i)
    {
        Drawable drawable;
        drawable.AddDescriptor<SceneDescriptor>({i, {1, 2, 3, 4}});
        drawable.AddDescriptor<EngineDescriptor>({{1}});
        if (useMoves) parsed.push_back(std::move(drawable));
        else parsed.push_back(drawable);
    }
    std::multimap<int, Drawable> filtered;
    for (const auto& drawable : parsed)
    {
        auto copy = drawable; // Filtering must preserve the original descriptor.
        const int key = static_cast<int>(drawable.GetDescriptor<SceneDescriptor>().id % 16);
        if (useMoves) filtered.emplace(key, std::move(copy));
        else filtered.emplace(key, copy);
    }
    uint64_t sum = 0;
    for (const auto& [key, drawable] : filtered)
    {
        const auto& scene = drawable.GetDescriptor<SceneDescriptor>();
        const auto& engine = drawable.GetDescriptor<EngineDescriptor>();
        if (key != static_cast<int>(scene.id % 16) || engine.matrix[0] != 1) std::abort();
        sum += scene.id;
    }
    return sum;
}
int main()
{
    constexpr uint64_t expected = 2047ull * 2048ull / 2;
    if (run(false) != expected || run(true) != expected) return 1;
    std::vector<double> previous, current;
    uint64_t checksum = 0;
    auto measure = [&](bool moves) {
        auto start = std::chrono::steady_clock::now();
        checksum += run(moves);
        return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count();
    };
    for (int i = 0; i < 11; ++i)
    {
        if (i % 2) { current.push_back(measure(true)); previous.push_back(measure(false)); }
        else { previous.push_back(measure(false)); current.push_back(measure(true)); }
    }
    std::sort(previous.begin(), previous.end());
    std::sort(current.begin(), current.end());
    std::cout << "2048 drawable preparation median us: previous=" << previous[5]
              << " moved=" << current[5] << " checksum=" << checksum << '\n';
}
