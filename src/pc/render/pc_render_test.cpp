// Behavior tests for the first seven PC-native render translations. The mock
// implementations stand in for the unresolved target-specific helper routines.

#include "render.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iostream>
#include <utility>
#include <vector>

namespace {

struct RecordedInitialization {
    const void *target;
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t mode;
    std::uint32_t flag;
};

struct RecordedResize {
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t mode;
};

struct RecordedOffsets {
    std::uint32_t offsetX;
    std::uint32_t offsetY;
};

struct RecordedLayerInitialization {
    aoe2::pc::TerrainLayer *self;
    std::uint32_t twiceExtent;
    std::uint32_t extent;
    std::uint32_t stride;
    std::int32_t left;
    std::int32_t right;
    std::uint32_t maximumCells;
};

struct RecordedLayerBounds {
    aoe2::pc::TerrainLayer *self;
    std::int32_t left;
    std::int32_t top;
    std::int32_t right;
    std::int32_t bottom;
};

struct TestState {
    std::vector<std::uint32_t> allocationSizes;
    std::vector<void *> freedPointers;
    std::vector<std::pair<const char *, std::uint32_t> > constructions;
    std::vector<void *> surfaceDestructions;
    std::vector<void *> releasedPointers;
    std::vector<RecordedInitialization> initializations;
    std::vector<RecordedResize> resizes;
    std::vector<RecordedOffsets> offsetUpdates;
    std::vector<RecordedLayerInitialization> layerInitializations;
    std::vector<RecordedLayerBounds> layerBounds;
};

TestState &state() {
    static TestState value;
    return value;
}

std::size_t surfaceAllocationIndex = 0;
std::size_t layerAllocationIndex = 0;
std::size_t blendTableAllocationIndex = 0;

alignas(aoe2::pc::GraphicSurface) std::uint8_t fullMapStorage[sizeof(aoe2::pc::GraphicSurface)];
alignas(aoe2::pc::GraphicSurface) std::uint8_t terrainStorage[sizeof(aoe2::pc::GraphicSurface)];
alignas(void *) std::uint8_t layerPrimaryStorage[0x7c];
alignas(void *) std::uint8_t layerSecondaryStorage[0x7c];
alignas(4) std::uint32_t blendMaskStorage[0x100];
alignas(4) std::uint8_t blendCombinationStorage[0x100][4];

constexpr int kMismatch = 2;
constexpr int kUnexpectedCall = 3;

} // namespace

extern "C" void *AllocateMemory_006137B0(std::uint32_t size) {
    state().allocationSizes.push_back(size);
    if (size == 0x208) {
        ++surfaceAllocationIndex;
        if (surfaceAllocationIndex == 1)
            return fullMapStorage;
        if (surfaceAllocationIndex == 2)
            return terrainStorage;
        return nullptr;
    }
    if (size == 0x7c) {
        ++layerAllocationIndex;
        const std::size_t slot = (layerAllocationIndex - 1) % 2;
        return slot == 0 ? layerPrimaryStorage : layerSecondaryStorage;
    }
    if (size == 0x400) {
        ++blendTableAllocationIndex;
        if (blendTableAllocationIndex == 1)
            return blendMaskStorage;
        if (blendTableAllocationIndex == 2)
            return blendCombinationStorage;
    }
    return nullptr;
}

extern "C" void FreeMemory_006137BE(void *pointer) {
    state().freedPointers.push_back(pointer);
}

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    state().releasedPointers.push_back(pointer);
}

extern "C" void InitializeTerrainLayer_00422EF0(aoe2::pc::TerrainLayer *self, std::uint32_t twiceExtent, std::uint32_t extent, std::uint32_t stride,
                                                std::int32_t left, std::int32_t right, std::uint32_t maximumCells) {
    state().layerInitializations.push_back({self, twiceExtent, extent, stride, left, right, maximumCells});
}

extern "C" void SetTerrainLayerBounds_004231A0(aoe2::pc::TerrainLayer *self, std::int32_t left, std::int32_t top, std::int32_t right,
                                               std::int32_t bottom) {
    state().layerBounds.push_back({self, left, top, right, bottom});
}

namespace aoe2::pc {

GraphicSurface::GraphicSurface(const char *name, std::uint32_t type) {
    state().constructions.emplace_back(name, type);
}

GraphicSurface::~GraphicSurface() {
    state().surfaceDestructions.push_back(this);
}

void GraphicSurface::Initialize(const void *target, std::uint32_t width, std::uint32_t height, std::uint32_t mode, std::uint32_t flag) {
    state().initializations.push_back({target, width, height, mode, flag});
}

void GraphicSurface::Resize(std::uint32_t width, std::uint32_t height, std::uint32_t mode) {
    state().resizes.push_back({width, height, mode});
}

void GraphicSurface::UpdateOffsets(std::uint32_t offsetX, std::uint32_t offsetY) {
    state().offsetUpdates.push_back({offsetX, offsetY});
}

} // namespace aoe2::pc

int main() {
    TestState &tracking = state();

    std::uint32_t renderTarget = 0x12345678;
    aoe2::pc::RenderDimensions dimensions{};
    dimensions.field18 = 0x1024;
    dimensions.field1c = 0x0768;

    aoe2::pc::RenderManager manager{};
    manager.primaryRenderTarget = &renderTarget;
    manager.dimensions = &dimensions;
    manager.fullMapMode = 0;
    manager.fullMapSurface = nullptr;
    manager.terrainSurface = nullptr;
    manager.terrainLayerPrimary = nullptr;
    manager.terrainLayerSecondary = nullptr;

    manager.SetFullMapMode(0);
    if (!tracking.allocationSizes.empty())
        return kUnexpectedCall;
    if (manager.fullMapMode != 0)
        return kMismatch;
    if (manager.GetActiveRenderTarget() != &renderTarget)
        return kMismatch;

    manager.SetFullMapMode(1);
    if (tracking.allocationSizes != std::vector<std::uint32_t>{0x208}) {
        return kMismatch;
    }
    if (tracking.constructions.size() != 1)
        return kUnexpectedCall;
    if (tracking.constructions[0].first == nullptr || std::strcmp(tracking.constructions[0].first, "Full Map Buffer") != 0 ||
        tracking.constructions[0].second != 1) {
        return kMismatch;
    }
    if (tracking.initializations.size() != 1)
        return kUnexpectedCall;
    if (tracking.initializations[0].target != &renderTarget || tracking.initializations[0].width != dimensions.field18 ||
        tracking.initializations[0].height != dimensions.field1c || tracking.initializations[0].mode != 0 || tracking.initializations[0].flag != 0) {
        return kMismatch;
    }
    if (manager.fullMapSurface != reinterpret_cast<aoe2::pc::GraphicSurface *>(fullMapStorage)) {
        return kMismatch;
    }

    manager.SetFullMapMode(1);
    if (tracking.allocationSizes.size() != 1)
        return kUnexpectedCall;
    if (tracking.constructions.size() != 1)
        return kUnexpectedCall;
    if (tracking.initializations.size() != 1)
        return kUnexpectedCall;
    if (manager.GetActiveRenderTarget() != fullMapStorage)
        return kMismatch;

    manager.terrainWidth = 0;
    manager.terrainHeight = 0;
    if (!manager.EnsureTerrainBuffer())
        return kMismatch;
    if (tracking.allocationSizes.size() != 1)
        return kUnexpectedCall;
    if (!tracking.layerInitializations.empty())
        return kUnexpectedCall;

    manager.terrainWidth = 0x80;
    manager.terrainHeight = 0x50;
    manager.terrainField2E4 = 0x111;
    manager.terrainField2E8 = 0x222;
    if (!manager.EnsureTerrainBuffer())
        return kMismatch;

    if (tracking.allocationSizes != std::vector<std::uint32_t>{0x208, 0x208, 0x7c, 0x7c}) {
        return kMismatch;
    }
    if (tracking.constructions.size() != 2)
        return kUnexpectedCall;
    if (tracking.constructions[1].first == nullptr || std::strcmp(tracking.constructions[1].first, "Terrain Buffer") != 0 ||
        tracking.constructions[1].second != 0) {
        return kMismatch;
    }
    if (tracking.initializations.size() != 2)
        return kUnexpectedCall;
    if (tracking.initializations[1].target != &renderTarget || tracking.initializations[1].width != 0x80 ||
        tracking.initializations[1].height != 0x50 || tracking.initializations[1].mode != 1 || tracking.initializations[1].flag != 0) {
        return kMismatch;
    }
    if (tracking.resizes.size() != 1 || tracking.resizes[0].width != 0x80 || tracking.resizes[0].height != 0x50 || tracking.resizes[0].mode != 1) {
        return kMismatch;
    }
    if (tracking.offsetUpdates.size() != 1 || tracking.offsetUpdates[0].offsetX != 0 || tracking.offsetUpdates[0].offsetY != 0) {
        return kMismatch;
    }
    if (manager.terrainField2E4 != 0 || manager.terrainField2E8 != 0) {
        return kMismatch;
    }
    if (tracking.layerInitializations.size() != 2)
        return kUnexpectedCall;
    for (const auto &initialization : tracking.layerInitializations) {
        if (initialization.twiceExtent != 0x424 || initialization.extent != 0x212 || initialization.stride != 0x50 || initialization.left != -200 ||
            initialization.right != 0x149 || initialization.maximumCells != 0x28) {
            return kMismatch;
        }
    }
    if (tracking.layerInitializations[0].self != reinterpret_cast<aoe2::pc::TerrainLayer *>(layerPrimaryStorage) ||
        tracking.layerInitializations[1].self != reinterpret_cast<aoe2::pc::TerrainLayer *>(layerSecondaryStorage)) {
        return kMismatch;
    }
    if (tracking.layerBounds.size() != 2)
        return kUnexpectedCall;
    for (const auto &bounds : tracking.layerBounds) {
        if (bounds.left != 0 || bounds.top != 0 || bounds.right != 0x7f || bounds.bottom != 0x4f) {
            return kMismatch;
        }
    }
    if (tracking.layerBounds[0].self != reinterpret_cast<aoe2::pc::TerrainLayer *>(layerPrimaryStorage) ||
        tracking.layerBounds[1].self != reinterpret_cast<aoe2::pc::TerrainLayer *>(layerSecondaryStorage)) {
        return kMismatch;
    }
    if (manager.terrainSurface != reinterpret_cast<aoe2::pc::GraphicSurface *>(terrainStorage)) {
        return kMismatch;
    }
    if (manager.terrainLayerPrimary != reinterpret_cast<aoe2::pc::TerrainLayer *>(layerPrimaryStorage) ||
        manager.terrainLayerSecondary != reinterpret_cast<aoe2::pc::TerrainLayer *>(layerSecondaryStorage)) {
        return kMismatch;
    }
    if (!tracking.releasedPointers.empty()) {
        return kUnexpectedCall;
    }

    std::uint8_t nullPrimaryElementStorage = 0;
    void *nullPrimarySecondaryElements[1] = {&nullPrimaryElementStorage};
    void *nullPrimaryAuxiliary058[1] = {&nullPrimaryElementStorage};
    void *nullPrimaryAuxiliary05C[1] = {&nullPrimaryElementStorage};
    void *nullPrimaryAuxiliary060[1] = {&nullPrimaryElementStorage};
    void *nullPrimaryAuxiliary06C[1] = {&nullPrimaryElementStorage};
    aoe2::pc::TerrainLayer nullPrimaryLayer{};
    nullPrimaryLayer.primaryArray = nullptr;
    nullPrimaryLayer.secondaryArray = nullPrimarySecondaryElements;
    nullPrimaryLayer.elementCount = 0;
    nullPrimaryLayer.elementCapacity = 0;
    nullPrimaryLayer.auxiliaryArray058 = nullPrimaryAuxiliary058;
    nullPrimaryLayer.auxiliaryArray05C = nullPrimaryAuxiliary05C;
    nullPrimaryLayer.auxiliaryArray060 = nullPrimaryAuxiliary060;
    nullPrimaryLayer.auxiliaryArray06C = nullPrimaryAuxiliary06C;
    nullPrimaryLayer.Destroy();

    const void *const expectedNullPrimaryReleases[] = {
        nullPrimarySecondaryElements, nullPrimaryAuxiliary058, nullPrimaryAuxiliary05C, nullPrimaryAuxiliary060, nullPrimaryAuxiliary06C,
    };
    if (tracking.releasedPointers.size() != 5)
        return kUnexpectedCall;
    for (std::size_t index = 0; index < 5; ++index) {
        if (tracking.releasedPointers[index] != expectedNullPrimaryReleases[index]) {
            return kMismatch;
        }
    }
    if (nullPrimaryLayer.primaryArray != nullptr || nullPrimaryLayer.secondaryArray != nullPrimarySecondaryElements ||
        nullPrimaryLayer.elementCount != 0) {
        return kMismatch;
    }

    std::uint8_t primaryElementStorage = 0;
    void *primaryElements[2] = {&primaryElementStorage, nullptr};
    void *primarySecondaryElements[2] = {&primaryElementStorage, nullptr};
    void *primaryAuxiliary058[1] = {&primaryElementStorage};
    void *primaryAuxiliary05C[1] = {&primaryElementStorage};
    void *primaryAuxiliary060[1] = {&primaryElementStorage};
    void *primaryAuxiliary06C[1] = {&primaryElementStorage};

    std::uint8_t secondaryElementStorage = 0;
    void *secondaryElements[2] = {&secondaryElementStorage, nullptr};
    void *secondarySecondaryElements[2] = {&secondaryElementStorage, nullptr};
    void *secondaryAuxiliary058[1] = {&secondaryElementStorage};
    void *secondaryAuxiliary05C[1] = {&secondaryElementStorage};
    void *secondaryAuxiliary060[1] = {&secondaryElementStorage};
    void *secondaryAuxiliary06C[1] = {&secondaryElementStorage};

    auto *primaryLayer = reinterpret_cast<aoe2::pc::TerrainLayer *>(layerPrimaryStorage);
    auto *secondaryLayer = reinterpret_cast<aoe2::pc::TerrainLayer *>(layerSecondaryStorage);
    primaryLayer->primaryArray = primaryElements;
    primaryLayer->secondaryArray = primarySecondaryElements;
    primaryLayer->elementCount = 2;
    primaryLayer->elementCapacity = 2;
    primaryLayer->auxiliaryArray058 = primaryAuxiliary058;
    primaryLayer->auxiliaryArray05C = primaryAuxiliary05C;
    primaryLayer->auxiliaryArray060 = primaryAuxiliary060;
    primaryLayer->auxiliaryArray06C = primaryAuxiliary06C;
    secondaryLayer->primaryArray = secondaryElements;
    secondaryLayer->secondaryArray = secondarySecondaryElements;
    secondaryLayer->elementCount = -1;
    secondaryLayer->elementCapacity = 2;
    secondaryLayer->auxiliaryArray058 = secondaryAuxiliary058;
    secondaryLayer->auxiliaryArray05C = secondaryAuxiliary05C;
    secondaryLayer->auxiliaryArray060 = secondaryAuxiliary060;
    secondaryLayer->auxiliaryArray06C = secondaryAuxiliary06C;

    const auto allocationCount = tracking.allocationSizes.size();
    const auto releaseCount = tracking.releasedPointers.size();
    const auto constructionCount = tracking.constructions.size();
    const auto initializationCount = tracking.initializations.size();
    const auto layerInitializationCount = tracking.layerInitializations.size();
    const auto freeCount = tracking.freedPointers.size();

    if (!manager.EnsureTerrainBuffer())
        return kMismatch;
    if (tracking.allocationSizes.size() != allocationCount + 2 || tracking.allocationSizes[allocationCount] != 0x7c ||
        tracking.allocationSizes[allocationCount + 1] != 0x7c) {
        return kMismatch;
    }
    if (tracking.constructions.size() != constructionCount)
        return kUnexpectedCall;
    if (tracking.initializations.size() != initializationCount)
        return kUnexpectedCall;
    if (tracking.resizes.size() != 2 || tracking.resizes[1].width != 0x80 || tracking.resizes[1].height != 0x50 || tracking.resizes[1].mode != 1) {
        return kMismatch;
    }
    if (tracking.offsetUpdates.size() != 2)
        return kUnexpectedCall;
    if (tracking.layerInitializations.size() != layerInitializationCount + 2) {
        return kUnexpectedCall;
    }
    if (tracking.layerBounds.size() != 4)
        return kUnexpectedCall;

    const std::size_t newReleaseCount = tracking.releasedPointers.size() - releaseCount;
    if (newReleaseCount != 13)
        return kUnexpectedCall;
    const void *const expectedPrimaryReleases[] = {
        &primaryElementStorage, primaryElements,     primarySecondaryElements, primaryAuxiliary058,
        primaryAuxiliary05C,    primaryAuxiliary060, primaryAuxiliary06C,
    };
    const void *const expectedSecondaryReleases[] = {
        secondaryElements, secondarySecondaryElements, secondaryAuxiliary058, secondaryAuxiliary05C, secondaryAuxiliary060, secondaryAuxiliary06C,
    };
    std::size_t releaseIndex = releaseCount;
    for (const void *expected : expectedPrimaryReleases) {
        if (tracking.releasedPointers[releaseIndex++] != expected) {
            return kMismatch;
        }
    }
    for (const void *expected : expectedSecondaryReleases) {
        if (tracking.releasedPointers[releaseIndex++] != expected) {
            return kMismatch;
        }
    }

    if (tracking.freedPointers.size() != freeCount + 2 || tracking.freedPointers[freeCount] != layerPrimaryStorage ||
        tracking.freedPointers[freeCount + 1] != layerSecondaryStorage) {
        return kMismatch;
    }

    manager.ReleaseFullMapBuffer();
    if (tracking.surfaceDestructions.size() != 1 || tracking.surfaceDestructions[0] != reinterpret_cast<aoe2::pc::GraphicSurface *>(fullMapStorage)) {
        return kMismatch;
    }
    if (manager.fullMapSurface != nullptr || manager.fullMapMode != 0) {
        return kMismatch;
    }
    if (manager.GetActiveRenderTarget() != &renderTarget)
        return kMismatch;

    manager.ReleaseTerrainBuffer();
    if (tracking.surfaceDestructions.size() != 2 || tracking.surfaceDestructions[1] != reinterpret_cast<aoe2::pc::GraphicSurface *>(terrainStorage)) {
        return kMismatch;
    }
    if (tracking.freedPointers.size() != 4 || tracking.freedPointers[3] != terrainStorage) {
        return kMismatch;
    }
    if (manager.terrainSurface != nullptr)
        return kMismatch;
    if (tracking.releasedPointers.size() != 18)
        return kUnexpectedCall;

    const auto destructionCounts = tracking.surfaceDestructions.size();
    const auto releasedPointersFinal = tracking.releasedPointers.size();
    manager.SetFullMapMode(0);
    manager.ReleaseFullMapBuffer();
    manager.ReleaseTerrainBuffer();
    if (tracking.surfaceDestructions.size() != destructionCounts)
        return kUnexpectedCall;
    if (tracking.releasedPointers.size() != releasedPointersFinal)
        return kUnexpectedCall;
    if (tracking.allocationSizes.size() != 6)
        return kUnexpectedCall;

    manager.BuildBlendTables();
    if (tracking.allocationSizes.size() != 8 || tracking.allocationSizes[6] != 0x400 || tracking.allocationSizes[7] != 0x400) {
        return kMismatch;
    }
    if (manager.blendMaskTable != blendMaskStorage ||
        manager.blendCombinationTable != reinterpret_cast<std::uint8_t (*)[4]>(blendCombinationStorage)) {
        return kMismatch;
    }

    const auto expectBlendEntry = [&](std::uint32_t index, std::initializer_list<std::uint8_t> selected, std::uint32_t expectedMask) {
        std::uint8_t expected[4] = {0xff, 0xff, 0xff, 0xff};
        std::copy(selected.begin(), selected.end(), expected);

        std::uint32_t mask = 0;
        for (std::uint8_t code : selected) {
            mask |= 1u << code;
        }

        return manager.blendMaskTable[index] == expectedMask && manager.blendMaskTable[index] == mask &&
               std::equal(expected, expected + 4, manager.blendCombinationTable[index]);
    };

    const auto checkBlend = [&](const char *label, auto checker) {
        if (!checker()) {
            std::cerr << "blend mismatch: " << label << "\n";
            return false;
        }
        return true;
    };
    if (!checkBlend("00", [&] { return expectBlendEntry(0x00, {}, 0); }))
        return kMismatch;
    if (!checkBlend("01", [&] { return expectBlendEntry(0x01, {0x13}, 1u << 0x13); }))
        return kMismatch;
    if (!checkBlend("10", [&] { return expectBlendEntry(0x10, {0x0c}, 1u << 0x0c); }))
        return kMismatch;
    if (!checkBlend("0f",
                    [&] { return expectBlendEntry(0x0f, {0x13, 0x12, 0x10, 0x11}, (1u << 0x13) | (1u << 0x12) | (1u << 0x10) | (1u << 0x11)); })) {
        return kMismatch;
    }
    if (!checkBlend("37", [&] { return expectBlendEntry(0x37, {0x17}, 1u << 0x17); }))
        return kMismatch;
    if (!checkBlend("f0", [&] { return expectBlendEntry(0xf0, {0x1e}, 1u << 0x1e); }))
        return kMismatch;
    std::cout << "PASS: 7 PC-native render routines\n";
    return 0;
}
