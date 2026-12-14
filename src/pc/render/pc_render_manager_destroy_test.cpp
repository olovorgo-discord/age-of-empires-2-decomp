// Behavior tests for the RenderManager scalar and deleting destructors at
// 0x00418810 and 0x004187F0.

#include "../memory/win32_abi.h"

#include "render.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

enum class EventKind : std::uint8_t {
    Release,
    Decommit,
    Free,
    DeleteObject,
    SurfaceDestroy,
    CleanupRenderSupport,
    DestroyOwnedObject,
    SharedBaseCleanup,
};

struct Event {
    EventKind kind;
    void *pointer;
    std::uint32_t value;

    friend bool operator==(const Event &left, const Event &right) {
        return left.kind == right.kind && left.pointer == right.pointer && left.value == right.value;
    }
};

std::vector<Event> events;

void Record(EventKind kind, void *pointer, std::uint32_t value = 0) {
    events.push_back({kind, pointer, value});
}

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        std::exit(2);
    }
}

void CheckSamePointer(const void *actual, const void *expected, const char *what) {
    Check(actual == expected, what);
}

constexpr std::uint32_t kDirectSetter144Value = 0x12345678;
constexpr std::uint32_t kDirectSetter148Value = 0x23456789;
constexpr std::uint32_t kInitialGlobalState144 = 0xA1B2C3D4;
constexpr std::uint32_t kInitialGlobalState148 = 0xD4C3B2A1;

void *release034cOrderProbe = nullptr;
void *release378OrderProbe = nullptr;

void CheckEvents(const std::vector<Event> &expected) {
    if (events != expected) {
        std::cerr << "actual " << events.size() << " events, expected " << expected.size() << '\n';
        const std::size_t count = events.size() < expected.size() ? events.size() : expected.size();
        for (std::size_t index = 0; index < count; ++index) {
            if (!(events[index] == expected[index])) {
                std::cerr << "first mismatch at " << index << '\n';
                break;
            }
        }
        for (const Event &event : events) {
            std::cerr << "  actual kind=" << static_cast<int>(event.kind) << " pointer=" << event.pointer << " value=" << event.value << '\n';
        }
        for (const Event &event : expected) {
            std::cerr << "  expected kind=" << static_cast<int>(event.kind) << " pointer=" << event.pointer << " value=" << event.value << '\n';
        }
        std::exit(2);
    }
}

} // namespace

namespace aoe2::pc {

GraphicSurface::~GraphicSurface() {
    Record(EventKind::SurfaceDestroy, this);
}

} // namespace aoe2::pc

extern "C" aoe2::pc::GlobalStateObject *GlobalState_0078795C = nullptr;

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    Record(EventKind::Release, pointer);

    if (pointer == release034cOrderProbe) {
        Check(GlobalState_0078795C != nullptr, "global-state object is available before 0x00576B60");
        Check(GlobalState_0078795C->stateField144 == kInitialGlobalState144, "field +0x144 still has its pre-setter value at +0x34C release");
        Check(GlobalState_0078795C->stateField148 == kInitialGlobalState148, "field +0x148 still has its pre-setter value at +0x34C release");
    }
    if (pointer == release378OrderProbe) {
        Check(GlobalState_0078795C != nullptr, "global-state object is available before +0x378 release");
        Check(GlobalState_0078795C->stateField144 == 0, "field +0x144 is cleared before +0x378 release");
        Check(GlobalState_0078795C->stateField148 == 0, "field +0x148 is cleared before +0x378 release");
    }
}

extern "C" void FreeMemory_006137BE(void *pointer) {
    Record(EventKind::Free, pointer);
}

extern "C" std::int32_t DecommitVirtualMemory_00543950(void *address, std::uint32_t size) {
    static_cast<void>(size);
    Record(EventKind::Decommit, address);
    return 0;
}

extern "C" std::int32_t PC_WINAPI Import_VirtualFree_006350E8(void *address, std::uint32_t size, std::uint32_t freeType) {
    static_cast<void>(address);
    static_cast<void>(size);
    static_cast<void>(freeType);
    return 1;
}

extern "C" std::int32_t PC_WINAPI Import_DeleteObject_00635034(void *object) {
    Record(EventKind::DeleteObject, object);
    return 1;
}

extern "C" void CleanupRenderSupport_00586640(aoe2::pc::RenderSupportObject *self) {
    Record(EventKind::CleanupRenderSupport, self);
}

extern "C" void DestroyOwnedObject_004D70F0(void *self) {
    Record(EventKind::DestroyOwnedObject, self);
}

extern "C" void InvokeSharedBaseCleanup_00560F60(aoe2::pc::RenderManager *self) {
    Record(EventKind::SharedBaseCleanup, self);
}

extern "C" std::uint32_t RenderDataLoadedFlag_00683CC0 = 0;
extern "C" void *RenderDataTablePointer_00683C80 = nullptr;

int main() {
    std::uint8_t stockGdiObjectStorage = 0;
    std::uint8_t createdPenStorage = 0;
    std::uint8_t resource0164Storage = 0;
    std::uint8_t waterAllocationStorage = 0;
    std::uint8_t renderAssetAllocationStorage = 0;
    std::uint8_t renderSupportStorage = 0;
    std::uint8_t release034cStorage = 0;
    std::uint8_t ownedObject018cStorage = 0;
    std::uint8_t ownedObject0190Storage = 0;
    std::uint8_t ownedObject0194Storage = 0;
    std::uint8_t tileEdgeDataStorage = 0;
    std::uint8_t blockEdgeDataStorage = 0;
    std::uint8_t release02dcStorage = 0;
    std::uint8_t release02f0Storage = 0;
    std::uint8_t primaryElementStorage = 0;
    void *primaryElements[2] = {&primaryElementStorage, nullptr};
    void *primarySecondaryElements[2] = {&primaryElementStorage, nullptr};
    void *primaryAuxiliary058[1] = {&primaryElementStorage};
    void *primaryAuxiliary05C[1] = {&primaryElementStorage};
    void *primaryAuxiliary060[1] = {&primaryElementStorage};
    void *primaryAuxiliary06C[1] = {&primaryElementStorage};
    aoe2::pc::TerrainLayer terrainLayerPrimary{};
    terrainLayerPrimary.primaryArray = primaryElements;
    terrainLayerPrimary.secondaryArray = primarySecondaryElements;
    terrainLayerPrimary.elementCount = 2;
    terrainLayerPrimary.elementCapacity = 2;
    terrainLayerPrimary.auxiliaryArray058 = primaryAuxiliary058;
    terrainLayerPrimary.auxiliaryArray05C = primaryAuxiliary05C;
    terrainLayerPrimary.auxiliaryArray060 = primaryAuxiliary060;
    terrainLayerPrimary.auxiliaryArray06C = primaryAuxiliary06C;

    std::uint8_t secondaryElementStorage = 0;
    void *secondaryElements[2] = {&secondaryElementStorage, nullptr};
    void *secondarySecondaryElements[2] = {&secondaryElementStorage, nullptr};
    void *secondaryAuxiliary058[1] = {&secondaryElementStorage};
    void *secondaryAuxiliary05C[1] = {&secondaryElementStorage};
    void *secondaryAuxiliary060[1] = {&secondaryElementStorage};
    void *secondaryAuxiliary06C[1] = {&secondaryElementStorage};
    aoe2::pc::TerrainLayer terrainLayerSecondary{};
    terrainLayerSecondary.primaryArray = secondaryElements;
    terrainLayerSecondary.secondaryArray = secondarySecondaryElements;
    terrainLayerSecondary.elementCount = -1;
    terrainLayerSecondary.elementCapacity = 2;
    terrainLayerSecondary.auxiliaryArray058 = secondaryAuxiliary058;
    terrainLayerSecondary.auxiliaryArray05C = secondaryAuxiliary05C;
    terrainLayerSecondary.auxiliaryArray060 = secondaryAuxiliary060;
    terrainLayerSecondary.auxiliaryArray06C = secondaryAuxiliary06C;
    std::uint8_t allocatedArray0Storage = 0;
    std::uint8_t allocatedArray1Storage = 0;
    std::uint8_t allocatedArray2Storage = 0;
    std::uint8_t allocatedArray3Storage = 0;
    std::uint8_t allocatedArray4Storage = 0;
    aoe2::pc::GlobalStateObject globalState{};
    aoe2::pc::RenderManagerLinkedNode firstNode{};
    aoe2::pc::RenderManagerLinkedNode secondNode{};
    aoe2::pc::RenderManagerLinkedNode thirdNode{};
    std::uint8_t renderDataTableStorage = 0;
    std::uint8_t release378Storage = 0;

    alignas(aoe2::pc::GraphicSurface) std::uint8_t terrainSurfaceStorage[sizeof(aoe2::pc::GraphicSurface)] = {};
    alignas(aoe2::pc::GraphicSurface) std::uint8_t fullMapSurfaceStorage[sizeof(aoe2::pc::GraphicSurface)] = {};

    aoe2::pc::DynamicSlp waterAnimationSlp{};
    waterAnimationSlp.format = 1;
    waterAnimationSlp.allocation = &waterAllocationStorage;
    waterAnimationSlp.frameArray = nullptr;
    waterAnimationSlp.frameCount = 0;

    aoe2::pc::DynamicSlp renderAssetSlp{};
    renderAssetSlp.format = 1;
    renderAssetSlp.allocation = &renderAssetAllocationStorage;
    renderAssetSlp.frameArray = nullptr;
    renderAssetSlp.frameCount = 0;

    aoe2::pc::RenderManager manager{};
    manager.stockGdiObject = &stockGdiObjectStorage;
    manager.createdPen = &createdPenStorage;
    manager.resource0164 = &resource0164Storage;
    manager.waterAnimationSlp = &waterAnimationSlp;
    manager.ownedObject018c = &ownedObject018cStorage;
    manager.ownedObject0190 = &ownedObject0190Storage;
    manager.ownedObject0194 = &ownedObject0194Storage;
    manager.tileEdgeData = &tileEdgeDataStorage;
    manager.blockEdgeData = &blockEdgeDataStorage;
    manager.edgeTransitionTable[0] = 0xAB;
    manager.release02dc = &release02dcStorage;
    manager.terrainField2E4 = 0x11223344;
    manager.terrainField2E8 = 0x55667788;
    manager.release02f0 = &release02f0Storage;
    manager.allocatedArrays310[0] = &allocatedArray0Storage;
    manager.allocatedArrays310[1] = &allocatedArray1Storage;
    manager.allocatedArrays310[2] = &allocatedArray2Storage;
    manager.allocatedArrays310[3] = &allocatedArray3Storage;
    manager.allocatedArrays310[4] = &allocatedArray4Storage;
    manager.fullMapMode = 1;
    manager.fullMapSurface = reinterpret_cast<aoe2::pc::GraphicSurface *>(fullMapSurfaceStorage);
    manager.terrainSurface = reinterpret_cast<aoe2::pc::GraphicSurface *>(terrainSurfaceStorage);
    manager.release034c = &release034cStorage;
    manager.terrainLayerPrimary = &terrainLayerPrimary;
    manager.terrainLayerSecondary = &terrainLayerSecondary;
    firstNode.next = &secondNode;
    secondNode.next = &thirdNode;
    thirdNode.next = nullptr;
    manager.nodeChain374 = &firstNode;
    manager.release378 = &release378Storage;
    manager.renderSupportObject = reinterpret_cast<aoe2::pc::RenderSupportObject *>(&renderSupportStorage);
    manager.renderAssetObject = &renderAssetSlp;

    globalState.SetStateField144(kDirectSetter144Value);
    Check(globalState.stateField144 == kDirectSetter144Value, "setter at 0x00576B60 stores its argument at +0x144");
    Check(globalState.stateField148 == 0, "setter at 0x00576B60 leaves +0x148 unchanged");
    globalState.SetStateField148(kDirectSetter148Value);
    Check(globalState.stateField148 == kDirectSetter148Value, "setter at 0x00576B70 stores its argument at +0x148");
    Check(globalState.stateField144 == kDirectSetter144Value, "setter at 0x00576B70 leaves +0x144 unchanged");

    RenderDataLoadedFlag_00683CC0 = 1;
    RenderDataTablePointer_00683C80 = &renderDataTableStorage;
    globalState.stateField144 = kInitialGlobalState144;
    globalState.stateField148 = kInitialGlobalState148;
    GlobalState_0078795C = &globalState;
    release034cOrderProbe = &release034cStorage;
    release378OrderProbe = &release378Storage;

    events.clear();
    manager.Destroy();

    Check(manager.vtablePointer == reinterpret_cast<void *>(0x00635f84), "scalar destructor restores the vtable pointer");
    Check(manager.waterAnimationSlp == nullptr, "water-animation SLP pointer is cleared");
    Check(manager.terrainSurface == nullptr, "terrain-surface pointer is cleared");
    Check(manager.createdPen == nullptr, "created GDI pen is cleared");
    Check(RenderDataLoadedFlag_00683CC0 == 0, "render-data loaded flag is cleared");
    Check(RenderDataTablePointer_00683C80 == nullptr, "render-data table pointer is cleared");
    Check(manager.renderAssetObject == nullptr, "render-data SLP pointer is cleared");

    CheckSamePointer(manager.stockGdiObject, &stockGdiObjectStorage, "stock GDI object is retained");
    CheckSamePointer(manager.resource0164, &resource0164Storage, "helper result at +0x164 is retained");
    CheckSamePointer(manager.release034c, &release034cStorage, "release pointer at +0x34C is retained");
    CheckSamePointer(manager.ownedObject018c, &ownedObject018cStorage, "owned object at +0x18C is retained");
    CheckSamePointer(manager.ownedObject0190, &ownedObject0190Storage, "owned object at +0x190 is retained");
    CheckSamePointer(manager.ownedObject0194, &ownedObject0194Storage, "owned object at +0x194 is retained");
    CheckSamePointer(manager.tileEdgeData, &tileEdgeDataStorage, "tile-edge data pointer is retained");
    CheckSamePointer(manager.blockEdgeData, &blockEdgeDataStorage, "block-edge data pointer is retained");
    Check(manager.terrainField2E4 == 0x11223344, "terrain field +0x2E4 is retained");
    Check(manager.terrainField2E8 == 0x55667788, "terrain field +0x2E8 is retained");
    CheckSamePointer(manager.release02dc, &release02dcStorage, "release pointer at +0x2DC is retained");
    CheckSamePointer(manager.release02f0, &release02f0Storage, "release pointer at +0x2F0 is retained");
    for (std::size_t index = 0; index < 5; ++index) {
        Check(manager.allocatedArrays310[index] != nullptr, "allocated array pointer is retained");
    }
    Check(manager.fullMapMode == 1, "full-map mode is retained");
    CheckSamePointer(manager.fullMapSurface, fullMapSurfaceStorage, "full-map surface pointer is retained");
    CheckSamePointer(manager.nodeChain374, nullptr, "node-chain head is cleared by 0x00421D00");
    CheckSamePointer(firstNode.next, &secondNode, "first node next pointer is not cleared");
    CheckSamePointer(secondNode.next, &thirdNode, "second node next pointer is not cleared");
    CheckSamePointer(thirdNode.next, nullptr, "third node next pointer remains null");
    CheckSamePointer(manager.release378, &release378Storage, "release pointer at +0x378 is retained");
    CheckSamePointer(waterAnimationSlp.allocation, &waterAllocationStorage, "water-animation internal allocation is retained");
    CheckSamePointer(renderAssetSlp.allocation, &renderAssetAllocationStorage, "render-data internal allocation is retained");
    CheckSamePointer(terrainLayerPrimary.primaryArray, primaryElements, "primary terrain layer array at +0x00 is retained");
    CheckSamePointer(terrainLayerPrimary.secondaryArray, primarySecondaryElements, "primary terrain layer array at +0x04 is retained");
    Check(terrainLayerPrimary.elementCount == 2, "primary terrain layer element count is retained");
    CheckSamePointer(terrainLayerPrimary.auxiliaryArray058, primaryAuxiliary058, "primary terrain layer array at +0x58 is retained");
    CheckSamePointer(terrainLayerPrimary.auxiliaryArray05C, primaryAuxiliary05C, "primary terrain layer array at +0x5C is retained");
    CheckSamePointer(terrainLayerPrimary.auxiliaryArray060, primaryAuxiliary060, "primary terrain layer array at +0x60 is retained");
    CheckSamePointer(terrainLayerPrimary.auxiliaryArray06C, primaryAuxiliary06C, "primary terrain layer array at +0x6C is retained");
    CheckSamePointer(terrainLayerSecondary.primaryArray, secondaryElements, "secondary terrain layer array at +0x00 is retained");
    CheckSamePointer(terrainLayerSecondary.secondaryArray, secondarySecondaryElements, "secondary terrain layer array at +0x04 is retained");
    Check(terrainLayerSecondary.elementCount == -1, "secondary terrain layer element count is retained");
    CheckSamePointer(terrainLayerSecondary.auxiliaryArray058, secondaryAuxiliary058, "secondary terrain layer array at +0x58 is retained");
    CheckSamePointer(terrainLayerSecondary.auxiliaryArray05C, secondaryAuxiliary05C, "secondary terrain layer array at +0x5C is retained");
    CheckSamePointer(terrainLayerSecondary.auxiliaryArray060, secondaryAuxiliary060, "secondary terrain layer array at +0x60 is retained");
    CheckSamePointer(terrainLayerSecondary.auxiliaryArray06C, secondaryAuxiliary06C, "secondary terrain layer array at +0x6C is retained");
    Check(globalState.stateField144 == 0, "global-state field +0x144 is cleared");
    Check(globalState.stateField148 == 0, "global-state field +0x148 is cleared");

    CheckEvents({
        {EventKind::Release, &waterAllocationStorage},
        {EventKind::Free, &waterAnimationSlp},
        {EventKind::SurfaceDestroy, terrainSurfaceStorage},
        {EventKind::Free, terrainSurfaceStorage},
        {EventKind::DeleteObject, &createdPenStorage},
        {EventKind::CleanupRenderSupport, &renderSupportStorage},
        {EventKind::Release, &renderAssetAllocationStorage},
        {EventKind::Free, &renderAssetSlp},
        {EventKind::Release, &release034cStorage},
        {EventKind::DestroyOwnedObject, &ownedObject018cStorage},
        {EventKind::Free, &ownedObject018cStorage},
        {EventKind::DestroyOwnedObject, &ownedObject0190Storage},
        {EventKind::Free, &ownedObject0190Storage},
        {EventKind::DestroyOwnedObject, &ownedObject0194Storage},
        {EventKind::Free, &ownedObject0194Storage},
        {EventKind::Free, &tileEdgeDataStorage},
        {EventKind::Free, &blockEdgeDataStorage},
        {EventKind::Release, &release02dcStorage},
        {EventKind::Release, &release02f0Storage},
        {EventKind::Release, &primaryElementStorage},
        {EventKind::Release, primaryElements},
        {EventKind::Release, primarySecondaryElements},
        {EventKind::Release, primaryAuxiliary058},
        {EventKind::Release, primaryAuxiliary05C},
        {EventKind::Release, primaryAuxiliary060},
        {EventKind::Release, primaryAuxiliary06C},
        {EventKind::Free, &terrainLayerPrimary},
        {EventKind::Release, secondaryElements},
        {EventKind::Release, secondarySecondaryElements},
        {EventKind::Release, secondaryAuxiliary058},
        {EventKind::Release, secondaryAuxiliary05C},
        {EventKind::Release, secondaryAuxiliary060},
        {EventKind::Release, secondaryAuxiliary06C},
        {EventKind::Free, &terrainLayerSecondary},
        {EventKind::Release, &allocatedArray0Storage},
        {EventKind::Release, &allocatedArray1Storage},
        {EventKind::Release, &allocatedArray2Storage},
        {EventKind::Release, &allocatedArray3Storage},
        {EventKind::Release, &allocatedArray4Storage},
        {EventKind::Release, &release378Storage},
        {EventKind::Release, &firstNode},
        {EventKind::Release, &secondNode},
        {EventKind::Release, &thirdNode},
        {EventKind::SurfaceDestroy, fullMapSurfaceStorage},
        {EventKind::Free, fullMapSurfaceStorage},
        {EventKind::SharedBaseCleanup, &manager},
        {EventKind::SharedBaseCleanup, &manager},
    });

    aoe2::pc::RenderManager flagsZeroManager{};
    globalState.stateField144 = 0x11111111;
    globalState.stateField148 = 0x22222222;
    events.clear();
    aoe2::pc::RenderManager *flagsZeroResult = flagsZeroManager.DeletingDestroy(0);
    Check(flagsZeroResult == &flagsZeroManager, "deleting destructor returns the object");
    CheckEvents({
        {EventKind::CleanupRenderSupport, nullptr},
        {EventKind::SharedBaseCleanup, &flagsZeroManager},
        {EventKind::SharedBaseCleanup, &flagsZeroManager},
    });
    Check(globalState.stateField144 == 0, "flags-zero destruction clears global-state field +0x144");
    Check(globalState.stateField148 == 0, "flags-zero destruction clears global-state field +0x148");

    aoe2::pc::RenderManager flagsOneManager{};
    globalState.stateField144 = 0x33333333;
    globalState.stateField148 = 0x44444444;
    events.clear();
    aoe2::pc::RenderManager *flagsOneResult = flagsOneManager.DeletingDestroy(1);
    Check(flagsOneResult == &flagsOneManager, "deleting destructor returns the object before freeing");
    CheckEvents({
        {EventKind::CleanupRenderSupport, nullptr},
        {EventKind::SharedBaseCleanup, &flagsOneManager},
        {EventKind::SharedBaseCleanup, &flagsOneManager},
        {EventKind::Free, &flagsOneManager},
    });
    Check(globalState.stateField144 == 0, "flags-one destruction clears global-state field +0x144");
    Check(globalState.stateField148 == 0, "flags-one destruction clears global-state field +0x148");

    std::cout << "PASS: RenderManager destructors 0x004187F0 and 0x00418810\n";
    return 0;
}
