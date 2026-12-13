// Behavior test for the PC-native render-data cleanup routine at 0x00419610.

#include "render.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace {

enum class EventKind : std::uint8_t {
    Free,
    CleanupRenderSupport,
    Release,
    Decommit,
};

struct CleanupEvent {
    EventKind kind;
    void *pointer;

    friend bool operator==(const CleanupEvent &left, const CleanupEvent &right) {
        return left.kind == right.kind && left.pointer == right.pointer;
    }
};

constexpr int kMismatch = 2;

std::vector<CleanupEvent> events;

void Record(EventKind kind, void *pointer) {
    events.push_back({kind, pointer});
}

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void VerifyLayoutContracts() {
    static_assert(offsetof(aoe2::pc::RenderManager, renderSupportObject) == 0x110);
    static_assert(offsetof(aoe2::pc::RenderManager, tileEdgeData) == 0x198);
    static_assert(offsetof(aoe2::pc::RenderManager, blockEdgeData) == 0x19c);
    static_assert(offsetof(aoe2::pc::RenderManager, edgeTransitionTable) == 0x1b4);
    static_assert(offsetof(aoe2::pc::RenderManager, viewIcmMaps) == 0x384);
    static_assert(offsetof(aoe2::pc::RenderManager, terrainTemplates) == 0x3AC);
    static_assert(offsetof(aoe2::pc::RenderManager, filterMapBlocks) == 0x3F0);
    static_assert(offsetof(aoe2::pc::RenderManager, loqMapBlocks) == 0x434);
    static_assert(offsetof(aoe2::pc::RenderManager, lightMapBlocks) == 0x478);
    static_assert(offsetof(aoe2::pc::RenderManager, patternMaskBlocks) == 0x4C0);
    static_assert(offsetof(aoe2::pc::RenderManager, blendGroups) == 0x560);
    static_assert(offsetof(aoe2::pc::RenderManager, blendMaskTable) == 0xBE8);
    static_assert(offsetof(aoe2::pc::RenderManager, blendCombinationTable) == 0xBEC);
    static_assert(offsetof(aoe2::pc::RenderManager, renderAssetObject) == 0xBF0);
}

template <std::size_t N> void FillAlternating(void *(&pointers)[N], std::uintptr_t seed) {
    for (std::size_t index = 0; index < N; ++index) {
        pointers[index] = (index % 3 == 2) ? nullptr : reinterpret_cast<void *>(seed++);
    }
}

template <std::size_t N> void ExpectPointersNull(void *const (&pointers)[N]) {
    for (void *pointer : pointers) {
        Check(pointer == nullptr, "cleared pointer");
    }
}

} // namespace

extern "C" void FreeMemory_006137BE(void *pointer) {
    Record(EventKind::Free, pointer);
}

extern "C" void CleanupRenderSupport_00586640(aoe2::pc::RenderSupportObject *self) {
    Record(EventKind::CleanupRenderSupport, self);
}

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    Record(EventKind::Release, pointer);
}

extern "C" std::int32_t DecommitVirtualMemory_00543950(
    void *address, std::uint32_t size) {
    static_cast<void>(size);
    Record(EventKind::Decommit, address);
    return 0;
}

int main() {
    VerifyLayoutContracts();

    aoe2::pc::RenderManager manager{};

    int renderSupportStorage = 0;
    std::uint8_t dynamicSlpAllocationStorage = 0;
    aoe2::pc::DynamicSlp dynamicSlp{};
    dynamicSlp.format = 1;
    dynamicSlp.allocation = &dynamicSlpAllocationStorage;
    dynamicSlp.frameArray = nullptr;
    dynamicSlp.frameCount = 0;
    manager.renderSupportObject = reinterpret_cast<aoe2::pc::RenderSupportObject *>(&renderSupportStorage);
    manager.renderAssetObject = &dynamicSlp;

    FillAlternating(manager.viewIcmMaps, 0x1000);
    FillAlternating(manager.terrainTemplates, 0x1100);
    FillAlternating(manager.filterMapBlocks, 0x1200);
    FillAlternating(manager.lightMapBlocks, 0x1300);
    FillAlternating(manager.patternMaskBlocks, 0x1400);
    FillAlternating(manager.loqMapBlocks, 0x1500);

    manager.blendMaskTable = reinterpret_cast<std::uint32_t *>(0x2000);
    manager.blendCombinationTable = reinterpret_cast<std::uint8_t (*)[4]>(0x2004);

    std::uint32_t preservedLayerCounts[9] = {};
    for (std::uint32_t groupIndex = 0; groupIndex < 9; ++groupIndex) {
        aoe2::pc::BlendGroup &group = manager.blendGroups[groupIndex];
        preservedLayerCounts[groupIndex] = 0x10 + groupIndex;
        group.layerCount = preservedLayerCounts[groupIndex];
        group.layerTable = reinterpret_cast<std::uint32_t *>(0x2100 + groupIndex * 0x100);
        for (std::uint32_t row = 0; row < 31; ++row) {
            if ((row + groupIndex) % 2 == 0) {
                group.layerRows[row] = reinterpret_cast<void *>(0x3000 + groupIndex * 0x100 + row);
                group.activeLayers[row] = 1;
            } else {
                group.layerRows[row] = nullptr;
                group.activeLayers[row] = static_cast<std::uint8_t>(row % 2);
            }
        }
    }

    std::vector<CleanupEvent> expected;
    expected.reserve(600);

    for (void *pointer : manager.viewIcmMaps) {
        if (pointer != nullptr)
            expected.push_back({EventKind::Free, pointer});
    }
    for (void *pointer : manager.terrainTemplates) {
        if (pointer != nullptr)
            expected.push_back({EventKind::Free, pointer});
    }
    for (void *pointer : manager.filterMapBlocks) {
        if (pointer != nullptr)
            expected.push_back({EventKind::Free, pointer});
    }
    for (void *pointer : manager.lightMapBlocks) {
        if (pointer != nullptr)
            expected.push_back({EventKind::Free, pointer});
    }
    for (void *pointer : manager.patternMaskBlocks) {
        if (pointer != nullptr)
            expected.push_back({EventKind::Free, pointer});
    }

    for (aoe2::pc::BlendGroup &group : manager.blendGroups) {
        for (void *row : group.layerRows) {
            if (row != nullptr)
                expected.push_back({EventKind::Free, row});
        }
        if (group.layerTable != nullptr) {
            expected.push_back({EventKind::Free, group.layerTable});
        }
    }

    expected.push_back({EventKind::Free, manager.blendMaskTable});
    expected.push_back({EventKind::Free, manager.blendCombinationTable});
    expected.push_back({EventKind::CleanupRenderSupport, manager.renderSupportObject});
    if (manager.renderAssetObject != nullptr) {
        expected.push_back({EventKind::Release, dynamicSlp.allocation});
        expected.push_back({EventKind::Free, manager.renderAssetObject});
    }
    for (void *pointer : manager.loqMapBlocks) {
        if (pointer != nullptr)
            expected.push_back({EventKind::Free, pointer});
    }

    manager.ReleaseRenderData();

    Check(events == expected, "exact cleanup event sequence");
    if (events != expected) {
        std::cerr << "actual events " << events.size() << ", expected " << expected.size() << '\n';
        const std::size_t count = events.size() < expected.size() ? events.size() : expected.size();
        for (std::size_t index = 0; index < count; ++index) {
            if (events[index].kind != expected[index].kind || events[index].pointer != expected[index].pointer) {
                std::cerr << "first mismatch at " << index << '\n';
                break;
            }
        }
        return kMismatch;
    }

    ExpectPointersNull(manager.viewIcmMaps);
    ExpectPointersNull(manager.terrainTemplates);
    ExpectPointersNull(manager.filterMapBlocks);
    ExpectPointersNull(manager.lightMapBlocks);
    ExpectPointersNull(manager.patternMaskBlocks);
    ExpectPointersNull(manager.loqMapBlocks);

    for (std::uint32_t groupIndex = 0; groupIndex < 9; ++groupIndex) {
        aoe2::pc::BlendGroup &group = manager.blendGroups[groupIndex];
        Check(group.layerCount == preservedLayerCounts[groupIndex], "layer count survives cleanup");
        Check(group.layerTable == nullptr, "mode table pointer cleared");
        for (std::uint32_t row = 0; row < 31; ++row) {
            if ((row + groupIndex) % 2 == 0) {
                Check(group.layerRows[row] == nullptr, "active row pointer cleared");
                Check(group.activeLayers[row] == 0, "active row flag cleared");
            } else {
                Check(group.layerRows[row] == nullptr, "inactive row pointer remains null");
                Check(group.activeLayers[row] == static_cast<std::uint8_t>(row % 2), "inactive row flag preserved");
            }
        }
    }

    Check(manager.blendMaskTable == nullptr, "blend mask table cleared");
    Check(manager.blendCombinationTable == nullptr, "blend combination table cleared");
    Check(manager.renderAssetObject == nullptr, "dynamically generated SLP object cleared");
    Check(manager.renderSupportObject == reinterpret_cast<aoe2::pc::RenderSupportObject *>(&renderSupportStorage),
          "render-support object pointer survives cleanup");
    std::cout << "PASS: PC render-data cleanup 0x00419610\n";
    return 0;
}
