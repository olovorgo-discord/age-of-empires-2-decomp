// Behavior tests for the first five PC-native render translations. The mock
// implementations stand in for the unresolved target-specific helper routines.

#include "render.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <utility>
#include <vector>

namespace {

struct RecordedInitialization {
    std::uint32_t target;
    std::uint32_t field18;
    std::uint32_t field1c;
    std::uint32_t field0;
    std::uint32_t field1;
};

struct TestState {
    std::vector<std::uint32_t> allocationSizes;
    std::vector<void *> freedPointers;
    std::vector<std::pair<const char *, std::uint32_t>> constructions;
    std::vector<void *> destructions;
    std::vector<RecordedInitialization> initializations;
};

TestState &state() {
    static TestState value;
    return value;
}

alignas(aoe2::pc::GraphicSurface)
std::uint8_t fullMapStorage[sizeof(aoe2::pc::GraphicSurface)];
alignas(aoe2::pc::GraphicSurface)
std::uint8_t terrainStorage[sizeof(aoe2::pc::GraphicSurface)];

constexpr int kMismatch = 2;
constexpr int kUnexpectedCall = 3;

}  // namespace

extern "C" void *AllocateMemory_006137B0(std::uint32_t size) {
    state().allocationSizes.push_back(size);
    return fullMapStorage;
}

extern "C" void FreeMemory_006137BE(void *pointer) {
    state().freedPointers.push_back(pointer);
}

namespace aoe2::pc {

GraphicSurface::GraphicSurface(const char *name, std::uint32_t type) {
    state().constructions.emplace_back(name, type);
}

GraphicSurface::~GraphicSurface() {
    state().destructions.push_back(this);
}

void GraphicSurface::Initialize(std::uint32_t target,
                                std::uint32_t field18,
                                std::uint32_t field1c,
                                std::uint32_t field0,
                                std::uint32_t field1) {
    state().initializations.push_back(
        {target, field18, field1c, field0, field1});
}

}  // namespace aoe2::pc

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

    manager.SetFullMapMode(0);
    if (!tracking.allocationSizes.empty()) return kUnexpectedCall;
    if (manager.fullMapMode != 0) return kMismatch;
    if (manager.GetActiveRenderTarget() != &renderTarget) return kMismatch;

    manager.SetFullMapMode(1);
    if (tracking.allocationSizes != std::vector<std::uint32_t>{0x208}) {
        return kMismatch;
    }
    if (tracking.constructions.size() != 1) return kUnexpectedCall;
    if (tracking.constructions[0].first == nullptr ||
        std::strcmp(tracking.constructions[0].first, "Full Map Buffer") != 0 ||
        tracking.constructions[0].second != 1) {
        return kMismatch;
    }
    if (tracking.initializations.size() != 1) return kUnexpectedCall;
    if (tracking.initializations[0].target != renderTarget ||
        tracking.initializations[0].field18 != dimensions.field18 ||
        tracking.initializations[0].field1c != dimensions.field1c ||
        tracking.initializations[0].field0 != 0 ||
        tracking.initializations[0].field1 != 0) {
        return kMismatch;
    }
    if (manager.fullMapSurface ==
        reinterpret_cast<aoe2::pc::GraphicSurface *>(fullMapStorage)) {
        if (manager.fullMapMode != 1) return kMismatch;
    } else {
        return kMismatch;
    }

    manager.SetFullMapMode(1);
    if (tracking.allocationSizes.size() != 1) return kUnexpectedCall;
    if (tracking.constructions.size() != 1) return kUnexpectedCall;
    if (tracking.initializations.size() != 1) return kUnexpectedCall;
    if (manager.GetActiveRenderTarget() != fullMapStorage) return kMismatch;

    manager.ReleaseFullMapBuffer();
    if (tracking.destructions.size() != 1 ||
        tracking.destructions[0] !=
            reinterpret_cast<aoe2::pc::GraphicSurface *>(fullMapStorage)) {
        return kMismatch;
    }
    if (tracking.freedPointers.size() != 1 ||
        tracking.freedPointers[0] != fullMapStorage) {
        return kMismatch;
    }
    if (manager.fullMapSurface != nullptr || manager.fullMapMode != 0) {
        return kMismatch;
    }
    if (manager.GetActiveRenderTarget() != &renderTarget) return kMismatch;

    manager.terrainSurface =
        reinterpret_cast<aoe2::pc::GraphicSurface *>(terrainStorage);
    manager.ReleaseTerrainBuffer();
    if (tracking.destructions.size() != 2 ||
        tracking.destructions[1] !=
            reinterpret_cast<aoe2::pc::GraphicSurface *>(terrainStorage)) {
        return kMismatch;
    }
    if (tracking.freedPointers.size() != 2 ||
        tracking.freedPointers[1] != terrainStorage) {
        return kMismatch;
    }
    if (manager.terrainSurface != nullptr) return kMismatch;

    const auto countsBefore = tracking.destructions.size();
    manager.SetFullMapMode(0);
    manager.ReleaseFullMapBuffer();
    manager.ReleaseTerrainBuffer();
    if (tracking.destructions.size() != countsBefore) return kUnexpectedCall;
    if (tracking.allocationSizes.size() != 1) return kUnexpectedCall;

    std::cout << "PASS: 5 PC-native render routines\n";
    return 0;
}
