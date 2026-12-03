#include <OvEditor/Utils/PickingCoordinates.h>
#include <OvUI/Plugins/DDSource.h>
#include <OvUI/Plugins/DDTarget.h>

#include <cassert>
#include <cstring>
#include <limits>
#include <new>

int main()
{
    using OvEditor::Utils::PickingCoordinates;
    auto topLeft = PickingCoordinates(0, 0, 100, 50);
    assert(topLeft && topLeft->first == 0 && topLeft->second == 49);
    auto bottomRight = PickingCoordinates(99.9f, 49.9f, 100, 50);
    assert(bottomRight && bottomRight->first == 99 && bottomRight->second == 0);
    assert(!PickingCoordinates(-1, 0, 100, 50));
    assert(!PickingCoordinates(0, -1, 100, 50));
    assert(!PickingCoordinates(100, 0, 100, 50));
    assert(!PickingCoordinates(0, 50, 100, 50));
    assert(!PickingCoordinates(0, 0, 0, 0));
    assert(!PickingCoordinates(std::numeric_limits<float>::quiet_NaN(), 0, 100, 50));

    // Poison the storage so omitted member initialization cannot pass by chance.
    using Target = OvUI::Plugins::DDTarget<int>;
    using Source = OvUI::Plugins::DDSource<int>;
    alignas(Target) unsigned char targetStorage[sizeof(Target)];
    alignas(Source) unsigned char sourceStorage[sizeof(Source)];
    std::memset(targetStorage, 0xff, sizeof targetStorage);
    std::memset(sourceStorage, 0xff, sizeof sourceStorage);
    auto* target = new (targetStorage) Target("test");
    auto* source = new (sourceStorage) Source("test", "", 0);
    assert(!target->IsHovered());
    assert(!source->IsDragged());
    target->~Target();
    source->~Source();
}
