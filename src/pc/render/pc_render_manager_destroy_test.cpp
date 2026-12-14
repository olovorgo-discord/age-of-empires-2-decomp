// Behavior tests for the RenderManager scalar and deleting destructors at
// 0x00418810 and 0x004187F0.

#include "../memory/win32_abi.h"

#include "render.h"

#include <cstdint>
#include <string>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

enum class EventKind : std::uint8_t {
    Release,
    Decommit,
    Free,
    DeleteObject,
    LinkedObjectNotify,
    SurfaceDestroy,
    CleanupRenderSupport,
};

struct Event {
    EventKind kind;
    void *pointer;
    std::uint32_t value;

    Event(EventKind eventKind, void *eventPointer = nullptr, std::uint32_t eventValue = 0)
        : kind(eventKind), pointer(eventPointer), value(eventValue) {}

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

class RecordingDoublyLinkedObjectList : public aoe2::pc::DoublyLinkedObjectList {
  public:
    void Method020(std::uint32_t argument) override {
        Record(EventKind::LinkedObjectNotify, this, argument);
    }
};

constexpr std::uint32_t kDirectSetter144Value = 0x12345678;
constexpr std::uint32_t kDirectSetter148Value = 0x23456789;
constexpr std::uint32_t kInitialGlobalState144 = 0xA1B2C3D4;
constexpr std::uint32_t kInitialGlobalState148 = 0xD4C3B2A1;

void *release034cOrderProbe = nullptr;
void *release378OrderProbe = nullptr;
aoe2::pc::SharedBaseObject *releaseCaptureTargetProbe = nullptr;
aoe2::pc::SharedBaseRegistry *releaseCaptureManagerProbe = nullptr;
std::uint32_t releaseCaptureCallCount = 0;
aoe2::pc::SharedBaseRegistry *removeReleaseRegistry = nullptr;
aoe2::pc::SharedBaseRegistryNode *removeReleaseNode = nullptr;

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
extern "C" aoe2::pc::SharedBaseRegistry SharedBaseRegistry_007861B8 = {};

extern "C" std::int32_t PC_WINAPI Import_ReleaseCapture_0063539C() {
    ++releaseCaptureCallCount;
    Check(releaseCaptureTargetProbe != nullptr,
          "ReleaseCapture observes the captured-input receiver");
    Check(releaseCaptureManagerProbe != nullptr,
          "ReleaseCapture observes the shared-base registry");
    Check(releaseCaptureTargetProbe->capturedInput068 != nullptr,
          "ReleaseCapture is called before the receiver's +0x68 field is cleared");
    Check(releaseCaptureManagerProbe->reference004 == nullptr,
          "the registry active object is cleared before ReleaseCapture is called");
    return 1;
}

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    Record(EventKind::Release, pointer);

    if (pointer == removeReleaseNode) {
        Check(removeReleaseRegistry != nullptr, "removal release observes its registry");
        Check(removeReleaseRegistry->sentinel014->next != removeReleaseNode,
              "removed node is already detached from the forward list");
        Check(removeReleaseNode->previous->next == removeReleaseNode->next,
              "removed node's previous link is repaired before release");
        Check(removeReleaseNode->next->previous == removeReleaseNode->previous,
              "removed node's next link is repaired before release");
    }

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

extern "C" std::uint32_t RenderDataLoadedFlag_00683CC0 = 0;
extern "C" void *RenderDataTablePointer_00683C80 = nullptr;

int main() {
    aoe2::pc::SharedBaseObject inputTargetA{};
    aoe2::pc::SharedBaseObject inputTargetB{};
    aoe2::pc::SharedBaseRegistry activeObjectRegistry{};
    activeObjectRegistry.SetActiveObject(&inputTargetA);
    Check(activeObjectRegistry.reference004 == &inputTargetA,
          "setter at 0x004370B0 stores the active shared-base object at +0x04");
    Check(activeObjectRegistry.GetActiveObject() == &inputTargetA,
          "getter at 0x00553EA0 returns the active shared-base object at +0x04");
    Check(activeObjectRegistry.reference004 == &inputTargetA,
          "getter at 0x00553EA0 does not modify the active shared-base object");
    activeObjectRegistry.SetActiveObject(&inputTargetB);
    Check(activeObjectRegistry.GetActiveObject() == &inputTargetB,
          "setter at 0x004370B0 replaces an existing active shared-base object");
    activeObjectRegistry.SetActiveObject(nullptr);
    Check(activeObjectRegistry.reference004 == nullptr && activeObjectRegistry.GetActiveObject() == nullptr,
          "setter at 0x004370B0 clears the active shared-base object");

    std::uint8_t capturedInputAStorage = 0;
    std::uint8_t capturedInputBStorage = 0;
    aoe2::pc::SharedBaseObject inputCaptureTarget{};
    aoe2::pc::SharedBaseObject otherInputCaptureTarget{};
    releaseCaptureTargetProbe = &inputCaptureTarget;
    releaseCaptureManagerProbe = &SharedBaseRegistry_007861B8;
    inputCaptureTarget.ReleaseCapturedInput();
    Check(inputCaptureTarget.capturedInput068 == nullptr,
          "cleanup at 0x00562850 returns when its +0x68 field is null");
    Check(releaseCaptureCallCount == 0,
          "a null +0x68 field does not call ReleaseCapture");

    inputCaptureTarget.capturedInput068 = &capturedInputAStorage;
    SharedBaseRegistry_007861B8.reference004 = &otherInputCaptureTarget;
    inputCaptureTarget.ReleaseCapturedInput();
    Check(inputCaptureTarget.capturedInput068 == nullptr,
          "cleanup clears +0x68 even when the registry object differs");
    Check(SharedBaseRegistry_007861B8.reference004 == &otherInputCaptureTarget,
          "a differing registry object is retained");
    Check(releaseCaptureCallCount == 0,
          "a differing registry object does not call ReleaseCapture");

    inputCaptureTarget.capturedInput068 = &capturedInputBStorage;
    SharedBaseRegistry_007861B8.reference004 = &inputCaptureTarget;
    inputCaptureTarget.ReleaseCapturedInput();
    Check(inputCaptureTarget.capturedInput068 == nullptr,
          "matching cleanup clears the receiver's +0x68 field");
    Check(SharedBaseRegistry_007861B8.reference004 == nullptr,
          "matching cleanup clears the registry active object");
    Check(releaseCaptureCallCount == 1,
          "matching cleanup calls ReleaseCapture exactly once");
    SharedBaseRegistry_007861B8.reference004 = nullptr;
    releaseCaptureTargetProbe = nullptr;
    releaseCaptureManagerProbe = nullptr;

    // Shared-base cleanup at 0x00560F60, case A: named object, active
    // registry membership, no linked node, and a non-null owner list. The
    // owner notification must fire after GDI deletion and before name release.
    const std::u16string cleanupName = u"cleanup-name";
    std::uint8_t cleanupCaptureStorage = 0;
    std::uint8_t cleanupField058Storage = 0;
    std::uint8_t cleanupGdiObjectStorage = 0;
    aoe2::pc::SharedBaseObject cleanupObject{};
    cleanupObject.sharedBaseName = cleanupName.c_str();
    cleanupObject.capturedInput068 = &cleanupCaptureStorage;
    cleanupObject.field058 = &cleanupField058Storage;
    cleanupObject.gdiObject08C = &cleanupGdiObjectStorage;

    aoe2::pc::SharedBaseObject cleanupOtherObject{};
    aoe2::pc::SharedBaseRegistryNode cleanupRegistryNode{};
    aoe2::pc::SharedBaseRegistryNode cleanupSentinel{};
    cleanupRegistryNode.object = &cleanupObject;
    cleanupRegistryNode.previous = &cleanupSentinel;
    cleanupRegistryNode.next = &cleanupSentinel;
    cleanupSentinel.previous = &cleanupRegistryNode;
    cleanupSentinel.next = &cleanupRegistryNode;

    aoe2::pc::SharedBaseRegistry cleanupRegistry{};
    cleanupRegistry.reference004 = &cleanupObject;
    cleanupRegistry.reference008 = &cleanupOtherObject;
    cleanupRegistry.reference00C = &cleanupObject;
    cleanupRegistry.reference010 = &cleanupOtherObject;
    cleanupRegistry.sentinel014 = &cleanupSentinel;
    cleanupRegistry.nodeCount018 = 1;
    cleanupRegistry.reference01C = &cleanupObject;

    RecordingDoublyLinkedObjectList cleanupList{};
    cleanupList.objectReference03C = &cleanupOtherObject;
    cleanupObject.linkedObjectList040 = &cleanupList;

    SharedBaseRegistry_007861B8 = cleanupRegistry;
    aoe2::pc::SharedBaseRegistry &cleanupActiveRegistry = SharedBaseRegistry_007861B8;
    releaseCaptureTargetProbe = &cleanupObject;
    releaseCaptureManagerProbe = &SharedBaseRegistry_007861B8;
    releaseCaptureCallCount = 0;
    events.clear();

    cleanupObject.Destroy();

    Check(cleanupObject.vtablePointer == reinterpret_cast<void *>(0x00642a90),
          "shared-base cleanup at 0x00560F60 restores its vtable pointer");
    Check(cleanupObject.capturedInput068 == nullptr,
          "shared-base cleanup releases captured input");
    Check(releaseCaptureCallCount == 1,
          "shared-base cleanup calls ReleaseCapture for the active object");
    Check(cleanupObject.sharedBaseName == cleanupName.c_str(),
          "shared-base cleanup releases but does not clear the name pointer");
    Check(cleanupObject.linkedObjectList040 == &cleanupList,
          "a null linked node retains the owner list pointer");
    Check(cleanupObject.linkedObjectNode054 == nullptr,
          "a null linked node remains null");
    Check(cleanupObject.field058 == nullptr,
          "shared-base cleanup clears +0x58 even when its node path is skipped");
    Check(cleanupObject.gdiObject08C == nullptr,
          "shared-base cleanup clears and deletes the GDI object");
    Check(cleanupActiveRegistry.nodeCount018 == 0,
          "shared-base cleanup removes the matching registry node");
    Check(cleanupSentinel.next == &cleanupSentinel && cleanupSentinel.previous == &cleanupSentinel,
          "shared-base cleanup restores the registry sentinel links");
    Check(cleanupActiveRegistry.reference004 == nullptr,
          "shared-base cleanup clears the matching reference at +0x04");
    Check(cleanupActiveRegistry.reference008 == &cleanupOtherObject,
          "shared-base cleanup retains the differing reference at +0x08");
    Check(cleanupActiveRegistry.reference00C == nullptr,
          "shared-base cleanup clears the matching reference at +0x0C");
    Check(cleanupActiveRegistry.reference010 == &cleanupOtherObject,
          "shared-base cleanup retains the differing reference at +0x10");
    Check(cleanupActiveRegistry.reference01C == nullptr,
          "shared-base cleanup clears the matching reference at +0x1C");
    CheckEvents({
        {EventKind::Release, &cleanupRegistryNode},
        {EventKind::DeleteObject, &cleanupGdiObjectStorage},
        {EventKind::LinkedObjectNotify, &cleanupList, 2},
        {EventKind::Release, reinterpret_cast<void *>(const_cast<char16_t *>(cleanupName.c_str()))},
    });

    releaseCaptureTargetProbe = nullptr;
    releaseCaptureManagerProbe = nullptr;
    SharedBaseRegistry_007861B8 = {};

    // Case B: a linked node exists. The node is detached and released, the
    // owner pointer is cleared first, and therefore Method020 is not called.
    std::uint8_t cleanupNodeStorage = 0;
    std::uint8_t cleanupNodeField058Storage = 0;
    aoe2::pc::SharedBaseObject cleanupNodeObject{};
    cleanupNodeObject.capturedInput068 = nullptr;
    cleanupNodeObject.field058 = &cleanupNodeField058Storage;
    cleanupNodeObject.gdiObject08C = nullptr;

    aoe2::pc::DoublyLinkedObjectNode cleanupNode{};
    cleanupNode.object = &cleanupNodeStorage;
    cleanupNode.previous = nullptr;
    cleanupNode.next = nullptr;

    RecordingDoublyLinkedObjectList cleanupNodeList{};
    cleanupNodeList.objectReference03C = &cleanupNodeStorage;
    cleanupNodeObject.linkedObjectList040 = &cleanupNodeList;
    cleanupNodeObject.linkedObjectNode054 = &cleanupNode;

    events.clear();
    cleanupNodeObject.Destroy();

    Check(cleanupNodeObject.vtablePointer == reinterpret_cast<void *>(0x00642a90),
          "node cleanup restores the shared-base vtable pointer");
    Check(cleanupNodeObject.capturedInput068 == nullptr,
          "node cleanup leaves a null captured-input field null");
    Check(cleanupNodeObject.sharedBaseName == nullptr,
          "node cleanup leaves a null name null");
    Check(cleanupNodeObject.linkedObjectList040 == nullptr,
          "node cleanup clears the owner list pointer");
    Check(cleanupNodeObject.linkedObjectNode054 == nullptr,
          "node cleanup clears the linked node pointer");
    Check(cleanupNode.previous == nullptr && cleanupNode.next == nullptr,
          "node cleanup leaves the detached node links null");
    Check(cleanupNodeObject.field058 == nullptr,
          "node cleanup clears +0x58 even when the GDI object is null");
    Check(cleanupNodeObject.gdiObject08C == nullptr,
          "node cleanup leaves a null GDI object null");
    CheckEvents({{EventKind::Release, &cleanupNode}});

    std::uint8_t stockGdiObjectStorage = 0;
    std::uint8_t createdPenStorage = 0;
    std::uint8_t resource0164Storage = 0;
    std::uint8_t waterAllocationStorage = 0;
    std::uint8_t renderAssetAllocationStorage = 0;
    std::uint8_t renderSupportStorage = 0;
    std::uint8_t release034cStorage = 0;
    std::uint8_t pointerReleaseElementStorage = 0;
    void *pointerReleasePrimary[2] = {&pointerReleaseElementStorage, nullptr};
    void *pointerReleaseSecondary[2] = {&pointerReleaseElementStorage, nullptr};
    aoe2::pc::RenderOwnedObject pointerReleaseProbe{};
    pointerReleaseProbe.primaryArray = pointerReleasePrimary;
    pointerReleaseProbe.secondaryArray = pointerReleaseSecondary;
    pointerReleaseProbe.elementCount = 2;
    pointerReleaseProbe.elementCapacity = 2;

    std::uint8_t ownedObject018cElementStorage = 0;
    void *ownedObject018cPrimary[2] = {&ownedObject018cElementStorage, nullptr};
    void *ownedObject018cSecondary[2] = {&ownedObject018cElementStorage, nullptr};
    std::uint8_t ownedObject018cAllocation0Storage = 0;
    std::uint8_t ownedObject018cAllocation1Storage = 0;
    std::uint8_t ownedObject018cAllocation2Storage = 0;
    std::uint8_t ownedObject018cAllocation3Storage = 0;
    std::uint8_t ownedObject018cAllocation4Storage = 0;
    void *ownedObject018cAllocations[5] = {
        &ownedObject018cAllocation0Storage, &ownedObject018cAllocation1Storage, &ownedObject018cAllocation2Storage,
        &ownedObject018cAllocation3Storage, &ownedObject018cAllocation4Storage,
    };
    aoe2::pc::RenderOwnedObject ownedObject018c{};
    ownedObject018c.primaryArray = ownedObject018cPrimary;
    ownedObject018c.secondaryArray = ownedObject018cSecondary;
    ownedObject018c.elementCount = 2;
    ownedObject018c.elementCapacity = 2;
    for (std::size_t index = 0; index < 5; ++index) {
        ownedObject018c.allocatedArrays03C[index] = ownedObject018cAllocations[index];
    }

    std::uint8_t ownedObject0190ElementStorage = 0;
    void *ownedObject0190Primary[2] = {&ownedObject0190ElementStorage, nullptr};
    void *ownedObject0190Secondary[2] = {&ownedObject0190ElementStorage, nullptr};
    std::uint8_t ownedObject0190Allocation0Storage = 0;
    std::uint8_t ownedObject0190Allocation2Storage = 0;
    std::uint8_t ownedObject0190Allocation4Storage = 0;
    void *ownedObject0190Allocations[5] = {
        &ownedObject0190Allocation0Storage, nullptr, &ownedObject0190Allocation2Storage, nullptr, &ownedObject0190Allocation4Storage,
    };
    aoe2::pc::RenderOwnedObject ownedObject0190{};
    ownedObject0190.primaryArray = ownedObject0190Primary;
    ownedObject0190.secondaryArray = ownedObject0190Secondary;
    ownedObject0190.elementCount = -1;
    ownedObject0190.elementCapacity = 2;
    for (std::size_t index = 0; index < 5; ++index) {
        ownedObject0190.allocatedArrays03C[index] = ownedObject0190Allocations[index];
    }

    std::uint8_t ownedObject0194ElementStorage = 0;
    void *ownedObject0194Secondary[2] = {&ownedObject0194ElementStorage, nullptr};
    std::uint8_t ownedObject0194Allocation0Storage = 0;
    std::uint8_t ownedObject0194Allocation1Storage = 0;
    std::uint8_t ownedObject0194Allocation2Storage = 0;
    std::uint8_t ownedObject0194Allocation3Storage = 0;
    std::uint8_t ownedObject0194Allocation4Storage = 0;
    void *ownedObject0194Allocations[5] = {
        &ownedObject0194Allocation0Storage, &ownedObject0194Allocation1Storage, &ownedObject0194Allocation2Storage,
        &ownedObject0194Allocation3Storage, &ownedObject0194Allocation4Storage,
    };
    aoe2::pc::RenderOwnedObject ownedObject0194{};
    ownedObject0194.primaryArray = nullptr;
    ownedObject0194.secondaryArray = ownedObject0194Secondary;
    ownedObject0194.elementCount = 0;
    ownedObject0194.elementCapacity = 2;
    for (std::size_t index = 0; index < 5; ++index) {
        ownedObject0194.allocatedArrays03C[index] = ownedObject0194Allocations[index];
    }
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
    const std::u16string sharedBaseNameStorage = u"shared-base-name";
    const std::u16string firstName = u"first";
    const std::u16string lowCodeUnitName = u"\u0100";
    const std::u16string differentHighCodeUnitName = u"\u0200";

    aoe2::pc::SharedBaseObject forgottenObject{};
    aoe2::pc::SharedBaseObject retainedObject{};
    aoe2::pc::SharedBaseObject duplicateObject{};
    aoe2::pc::SharedBaseObject absentObject{};
    aoe2::pc::SharedBaseObject namelessObject{};
    aoe2::pc::SharedBaseRegistryNode registryFirstNode{};
    aoe2::pc::SharedBaseRegistryNode registrySecondNode{};
    aoe2::pc::SharedBaseRegistryNode registryThirdNode{};
    aoe2::pc::SharedBaseRegistryNode sentinelNode{};
    forgottenObject.sharedBaseName = firstName.c_str();
    retainedObject.sharedBaseName = lowCodeUnitName.c_str();
    duplicateObject.sharedBaseName = firstName.c_str();
    registryFirstNode.object = &forgottenObject;
    registryFirstNode.previous = &sentinelNode;
    registryFirstNode.next = &registrySecondNode;
    registrySecondNode.object = &retainedObject;
    registrySecondNode.previous = &registryFirstNode;
    registrySecondNode.next = &registryThirdNode;
    registryThirdNode.object = &duplicateObject;
    registryThirdNode.previous = &registrySecondNode;
    registryThirdNode.next = &sentinelNode;
    sentinelNode.previous = &registryThirdNode;
    sentinelNode.next = &registryFirstNode;
    aoe2::pc::SharedBaseRegistry registry{};
    registry.sentinel014 = &sentinelNode;
    registry.nodeCount018 = 3;
    Check(registry.FindNodeByName(nullptr) == nullptr, "null name does not enter the registry search");
    Check(registry.FindNodeByName(firstName.c_str()) == &registryFirstNode, "finder at 0x00560600 returns the first matching node");
    Check(registry.FindNodeByName(lowCodeUnitName.c_str()) == &registrySecondNode, "finder compares complete 16-bit code units");
    Check(registry.FindNodeByName(differentHighCodeUnitName.c_str()) == nullptr,
          "low byte equals zero but the high code unit differs");
    Check(registry.nodeCount018 == 3, "finder leaves the registry count unchanged");
    absentObject.sharedBaseName = differentHighCodeUnitName.c_str();
    Check(registry.ContainsObject(nullptr) == 0, "membership at 0x00560570 rejects a null object");
    Check(registry.ContainsObject(&namelessObject) == 0,
          "membership passes a null name safely to the registry search");
    Check(registry.ContainsObject(&forgottenObject) == 1,
          "membership finds an object through its registered name");
    Check(registry.ContainsObject(&duplicateObject) == 1,
          "membership is name-based and can report a same-name object as found");
    Check(registry.ContainsObject(&retainedObject) == 1,
          "membership compares complete 16-bit code units");
    Check(registry.ContainsObject(&absentObject) == 0,
          "membership returns zero when the name is absent");
    Check(registry.nodeCount018 == 3 && registry.sentinel014 == &sentinelNode,
          "membership leaves the registry count and sentinel unchanged");
    Check(registry.FindNodeByName(firstName.c_str()) == &registryFirstNode,
          "membership does not change the first matching node");

    std::uint8_t linkedFirstObjectStorage = 0;
    std::uint8_t linkedMiddleObjectStorage = 0;
    std::uint8_t linkedLastObjectStorage = 0;
    std::uint8_t unrelatedObjectStorage = 0;
    aoe2::pc::DoublyLinkedObjectNode linkedFirstNode{};
    aoe2::pc::DoublyLinkedObjectNode linkedMiddleNode{};
    aoe2::pc::DoublyLinkedObjectNode linkedLastNode{};
    aoe2::pc::DoublyLinkedObjectList linkedList{};
    linkedFirstNode.object = &linkedFirstObjectStorage;
    linkedMiddleNode.object = &linkedMiddleObjectStorage;
    linkedLastNode.object = &linkedLastObjectStorage;
    linkedFirstNode.previous = nullptr;
    linkedFirstNode.next = &linkedMiddleNode;
    linkedMiddleNode.previous = &linkedFirstNode;
    linkedMiddleNode.next = &linkedLastNode;
    linkedLastNode.previous = &linkedMiddleNode;
    linkedLastNode.next = nullptr;
    linkedList.objectReference03C = &linkedMiddleObjectStorage;
    linkedList.first058 = &linkedFirstNode;
    linkedList.last05C = &linkedLastNode;
    linkedList.DetachNode(&linkedMiddleNode);
    Check(linkedList.first058 == &linkedFirstNode && linkedList.last05C == &linkedLastNode,
          "detachment at 0x00561180 retains unrelated head and tail nodes");
    Check(linkedFirstNode.next == &linkedLastNode && linkedLastNode.previous == &linkedFirstNode,
          "detachment repairs both neighbors of a middle node");
    Check(linkedMiddleNode.previous == nullptr && linkedMiddleNode.next == nullptr,
          "detachment clears the removed node's links");
    Check(linkedMiddleNode.object == &linkedMiddleObjectStorage,
          "detachment preserves the removed node's object pointer");
    Check(linkedList.objectReference03C == nullptr,
          "detachment clears the owner object reference when it equals the node object");

    linkedList.objectReference03C = &unrelatedObjectStorage;
    linkedFirstNode.previous = nullptr;
    linkedFirstNode.next = &linkedMiddleNode;
    linkedMiddleNode.previous = &linkedFirstNode;
    linkedMiddleNode.next = &linkedLastNode;
    linkedLastNode.previous = &linkedMiddleNode;
    linkedLastNode.next = nullptr;
    linkedList.first058 = &linkedFirstNode;
    linkedList.last05C = &linkedLastNode;
    linkedList.DetachNode(&linkedFirstNode);
    Check(linkedList.first058 == &linkedMiddleNode && linkedList.last05C == &linkedLastNode,
          "detaching the first node advances the owner head and retains the tail");
    Check(linkedMiddleNode.previous == nullptr && linkedLastNode.previous == &linkedMiddleNode,
          "detaching the first node clears its successor's previous link");
    Check(linkedFirstNode.previous == nullptr && linkedFirstNode.next == nullptr,
          "detaching the first node clears its own links");
    Check(linkedList.objectReference03C == &unrelatedObjectStorage,
          "an unrelated owner object reference survives node detachment");

    linkedFirstNode.previous = nullptr;
    linkedFirstNode.next = &linkedMiddleNode;
    linkedMiddleNode.previous = &linkedFirstNode;
    linkedMiddleNode.next = &linkedLastNode;
    linkedLastNode.previous = &linkedMiddleNode;
    linkedLastNode.next = nullptr;
    linkedList.first058 = &linkedFirstNode;
    linkedList.last05C = &linkedLastNode;
    linkedList.objectReference03C = &unrelatedObjectStorage;
    linkedList.DetachNode(&linkedLastNode);
    Check(linkedList.first058 == &linkedFirstNode && linkedList.last05C == &linkedMiddleNode,
          "detaching the last node retreats the owner tail and retains the head");
    Check(linkedFirstNode.next == &linkedMiddleNode && linkedMiddleNode.next == nullptr,
          "detaching the last node clears its predecessor's next link");
    Check(linkedLastNode.previous == nullptr && linkedLastNode.next == nullptr,
          "detaching the last node clears its own links");
    Check(linkedList.objectReference03C == &unrelatedObjectStorage,
          "an unrelated owner object reference survives last-node detachment");

    linkedLastNode.previous = nullptr;
    linkedLastNode.next = nullptr;
    linkedList.first058 = &linkedLastNode;
    linkedList.last05C = &linkedLastNode;
    linkedList.objectReference03C = &linkedLastObjectStorage;
    linkedList.DetachNode(&linkedLastNode);
    Check(linkedList.first058 == nullptr && linkedList.last05C == nullptr,
          "detaching the sole node clears the owner head and tail");
    Check(linkedList.objectReference03C == nullptr,
          "detaching the sole node clears a matching owner object reference");

    events.clear();
    removeReleaseRegistry = &registry;
    removeReleaseNode = nullptr;
    Check(registry.RemoveNodeByName(nullptr) == 0, "removal at 0x00560290 rejects a null name");
    Check(registry.RemoveNodeByName(differentHighCodeUnitName.c_str()) == 0,
          "removal rejects a name that differs in its high code unit");
    Check(events.empty(), "rejected removals do not release a node");
    Check(registry.nodeCount018 == 3 && registry.sentinel014 == &sentinelNode,
          "rejected removals preserve the count and sentinel");
    Check(sentinelNode.next == &registryFirstNode && registryFirstNode.next == &registrySecondNode
              && registrySecondNode.next == &registryThirdNode && registryThirdNode.next == &sentinelNode,
          "rejected removals preserve the complete forward chain");

    removeReleaseNode = &registryFirstNode;
    Check(registry.RemoveNodeByName(firstName.c_str()) == 1,
          "removal returns one after removing the first forward match");
    Check(registry.nodeCount018 == 2, "successful removal decrements the node count");
    Check(sentinelNode.next == &registrySecondNode && registrySecondNode.previous == &sentinelNode
              && registrySecondNode.next == &registryThirdNode && registryThirdNode.previous == &registrySecondNode,
          "first removal repairs the neighbors around the removed node");
    Check(registryFirstNode.previous == &sentinelNode && registryFirstNode.next == &registrySecondNode,
          "first removal does not rewrite the removed node's own links");
    Check(events.size() == 1 && events[0].kind == EventKind::Release && events[0].pointer == &registryFirstNode,
          "first removal releases the first node once");
    Check(events.size() == 1, "neighbor repair happens before the removed node is released");

    removeReleaseNode = &registryThirdNode;
    Check(registry.RemoveNodeByName(firstName.c_str()) == 1,
          "a repeated name removes the next forward match");
    Check(registry.nodeCount018 == 1, "the second successful removal decrements the count again");
    Check(sentinelNode.next == &registrySecondNode && registrySecondNode.previous == &sentinelNode
              && registrySecondNode.next == &sentinelNode && sentinelNode.previous == &registrySecondNode,
          "second removal leaves a single correctly linked node");
    Check(events.size() == 2 && events[1].pointer == &registryThirdNode,
          "the second removal releases the third node");

    removeReleaseNode = &registrySecondNode;
    Check(registry.RemoveNodeByName(lowCodeUnitName.c_str()) == 1,
          "removal compares complete 16-bit code units");
    Check(registry.nodeCount018 == 0, "removing the final node reaches a zero count");
    Check(sentinelNode.next == &sentinelNode && sentinelNode.previous == &sentinelNode,
          "removing the final node restores the circular sentinel links");
    Check(events.size() == 3 && events[2].pointer == &registrySecondNode,
          "the final removal releases the second node");
    removeReleaseRegistry = nullptr;
    removeReleaseNode = nullptr;

    registry.reference004 = &forgottenObject;
    registry.reference008 = &retainedObject;
    registry.reference00C = &forgottenObject;
    registry.reference010 = &forgottenObject;
    registry.sentinel014 = &sentinelNode;
    registry.nodeCount018 = 7;
    registry.reference01C = &retainedObject;
    registry.ClearReferencesToObject(&forgottenObject);
    Check(registry.reference004 == nullptr, "forgotten reference at +0x04 is cleared");
    Check(registry.reference008 == &retainedObject, "retained reference at +0x08 is preserved");
    Check(registry.reference00C == nullptr, "forgotten reference at +0x0C is cleared");
    Check(registry.reference010 == nullptr, "forgotten reference at +0x10 is cleared");
    Check(registry.reference01C == &retainedObject, "retained reference at +0x1C is preserved");
    Check(registry.sentinel014 == &sentinelNode && registry.nodeCount018 == 7, "registry sentinel and count are preserved");

    registry.reference004 = nullptr;
    registry.reference008 = &retainedObject;
    registry.reference00C = &forgottenObject;
    registry.reference010 = &forgottenObject;
    registry.reference01C = nullptr;
    registry.ClearReferencesToObject(nullptr);
    Check(registry.reference004 == nullptr, "null argument leaves null reference at +0x04 null");
    Check(registry.reference008 == &retainedObject, "null argument retains reference at +0x08");
    Check(registry.reference00C == &forgottenObject, "null argument retains reference at +0x0C");
    Check(registry.reference010 == &forgottenObject, "null argument retains reference at +0x10");
    Check(registry.reference01C == nullptr, "null argument leaves null reference at +0x1C null");
    Check(registry.sentinel014 == &sentinelNode && registry.nodeCount018 == 7, "null argument preserves registry sentinel and count");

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

    aoe2::pc::SharedBaseRegistryNode renderManagerRegistrySentinel{};
    renderManagerRegistrySentinel.previous = &renderManagerRegistrySentinel;
    renderManagerRegistrySentinel.next = &renderManagerRegistrySentinel;
    SharedBaseRegistry_007861B8 = {};
    SharedBaseRegistry_007861B8.sentinel014 = &renderManagerRegistrySentinel;

    aoe2::pc::RenderManager manager{};
    manager.stockGdiObject = &stockGdiObjectStorage;
    manager.createdPen = &createdPenStorage;
    manager.resource0164 = &resource0164Storage;
    manager.sharedBaseName = sharedBaseNameStorage.c_str();
    manager.waterAnimationSlp = &waterAnimationSlp;
    manager.ownedObject018c = &ownedObject018c;
    manager.ownedObject0190 = &ownedObject0190;
    manager.ownedObject0194 = &ownedObject0194;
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
    Check(std::u16string(manager.GetSharedBaseName()) == sharedBaseNameStorage, "getter at 0x00438F30 returns the shared-base name at +0x1C");
    pointerReleaseProbe.ReleasePointerList();
    manager.Destroy();

    Check(manager.vtablePointer == reinterpret_cast<void *>(0x00642a90),
          "scalar destructor ends with the shared-base vtable pointer");
    Check(manager.waterAnimationSlp == nullptr, "water-animation SLP pointer is cleared");
    Check(manager.terrainSurface == nullptr, "terrain-surface pointer is cleared");
    Check(manager.createdPen == nullptr, "created GDI pen is cleared");
    Check(RenderDataLoadedFlag_00683CC0 == 0, "render-data loaded flag is cleared");
    Check(RenderDataTablePointer_00683C80 == nullptr, "render-data table pointer is cleared");
    Check(manager.renderAssetObject == nullptr, "render-data SLP pointer is cleared");

    CheckSamePointer(manager.stockGdiObject, &stockGdiObjectStorage, "stock GDI object is retained");
    CheckSamePointer(manager.sharedBaseName, sharedBaseNameStorage.c_str(), "shared-base name at +0x1C is retained");
    CheckSamePointer(manager.resource0164, &resource0164Storage, "helper result at +0x164 is retained");
    CheckSamePointer(manager.release034c, &release034cStorage, "release pointer at +0x34C is retained");
    CheckSamePointer(manager.ownedObject018c, &ownedObject018c, "owned object at +0x18C is retained");
    CheckSamePointer(manager.ownedObject0190, &ownedObject0190, "owned object at +0x190 is retained");
    CheckSamePointer(manager.ownedObject0194, &ownedObject0194, "owned object at +0x194 is retained");
    CheckSamePointer(pointerReleaseProbe.primaryArray, pointerReleasePrimary, "pointer-release probe primary array at +0x00 is retained");
    CheckSamePointer(pointerReleaseProbe.secondaryArray, pointerReleaseSecondary, "pointer-release probe secondary array at +0x04 is retained");
    Check(pointerReleaseProbe.elementCount == 2, "pointer-release probe element count is retained");
    CheckSamePointer(ownedObject018c.primaryArray, ownedObject018cPrimary, "owned object at +0x18C retains its primary array");
    CheckSamePointer(ownedObject018c.secondaryArray, ownedObject018cSecondary, "owned object at +0x18C retains its secondary array");
    Check(ownedObject018c.elementCount == 2, "owned object at +0x18C retains its positive element count");
    CheckSamePointer(ownedObject0190.primaryArray, ownedObject0190Primary, "owned object at +0x190 retains its primary array");
    CheckSamePointer(ownedObject0190.secondaryArray, ownedObject0190Secondary, "owned object at +0x190 retains its secondary array");
    Check(ownedObject0190.elementCount == -1, "owned object at +0x190 retains its negative element count");
    Check(ownedObject0190.allocatedArrays03C[1] == nullptr, "owned object at +0x190 retains its null allocation at +0x40");
    Check(ownedObject0190.allocatedArrays03C[3] == nullptr, "owned object at +0x190 retains its null allocation at +0x48");
    CheckSamePointer(ownedObject0194.primaryArray, nullptr, "owned object at +0x194 retains its null primary array");
    CheckSamePointer(ownedObject0194.secondaryArray, ownedObject0194Secondary, "owned object at +0x194 retains its secondary array");
    Check(ownedObject0194.elementCount == 0, "owned object at +0x194 retains its zero element count");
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
        {EventKind::Release, &pointerReleaseElementStorage},
        {EventKind::Release, pointerReleasePrimary},
        {EventKind::Release, pointerReleaseSecondary},
        {EventKind::Release, &waterAllocationStorage},
        {EventKind::Free, &waterAnimationSlp},
        {EventKind::SurfaceDestroy, terrainSurfaceStorage},
        {EventKind::Free, terrainSurfaceStorage},
        {EventKind::DeleteObject, &createdPenStorage},
        {EventKind::CleanupRenderSupport, &renderSupportStorage},
        {EventKind::Release, &renderAssetAllocationStorage},
        {EventKind::Free, &renderAssetSlp},
        {EventKind::Release, &release034cStorage},
        {EventKind::Release, ownedObject018cAllocations[0]},
        {EventKind::Release, ownedObject018cAllocations[1]},
        {EventKind::Release, ownedObject018cAllocations[2]},
        {EventKind::Release, ownedObject018cAllocations[3]},
        {EventKind::Release, ownedObject018cAllocations[4]},
        {EventKind::Release, &ownedObject018cElementStorage},
        {EventKind::Release, ownedObject018cPrimary},
        {EventKind::Release, ownedObject018cSecondary},
        {EventKind::Free, &ownedObject018c},
        {EventKind::Release, ownedObject0190Allocations[0]},
        {EventKind::Release, ownedObject0190Allocations[2]},
        {EventKind::Release, ownedObject0190Allocations[4]},
        {EventKind::Release, ownedObject0190Primary},
        {EventKind::Release, ownedObject0190Secondary},
        {EventKind::Free, &ownedObject0190},
        {EventKind::Release, ownedObject0194Allocations[0]},
        {EventKind::Release, ownedObject0194Allocations[1]},
        {EventKind::Release, ownedObject0194Allocations[2]},
        {EventKind::Release, ownedObject0194Allocations[3]},
        {EventKind::Release, ownedObject0194Allocations[4]},
        {EventKind::Release, ownedObject0194Secondary},
        {EventKind::Free, &ownedObject0194},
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
        {EventKind::Release, reinterpret_cast<void *>(const_cast<char16_t *>(sharedBaseNameStorage.c_str()))},
        {EventKind::Release, reinterpret_cast<void *>(const_cast<char16_t *>(sharedBaseNameStorage.c_str()))},
    });

    aoe2::pc::RenderManager flagsZeroManager{};
    flagsZeroManager.sharedBaseName = sharedBaseNameStorage.c_str();
    globalState.stateField144 = 0x11111111;
    globalState.stateField148 = 0x22222222;
    events.clear();
    aoe2::pc::RenderManager *flagsZeroResult = flagsZeroManager.DeletingDestroy(0);
    Check(flagsZeroResult == &flagsZeroManager, "deleting destructor returns the object");
    CheckEvents({
        {EventKind::CleanupRenderSupport, nullptr},
        {EventKind::Release, reinterpret_cast<void *>(const_cast<char16_t *>(sharedBaseNameStorage.c_str()))},
        {EventKind::Release, reinterpret_cast<void *>(const_cast<char16_t *>(sharedBaseNameStorage.c_str()))},
    });
    Check(globalState.stateField144 == 0, "flags-zero destruction clears global-state field +0x144");
    Check(globalState.stateField148 == 0, "flags-zero destruction clears global-state field +0x148");

    aoe2::pc::RenderManager flagsOneManager{};
    flagsOneManager.sharedBaseName = sharedBaseNameStorage.c_str();
    globalState.stateField144 = 0x33333333;
    globalState.stateField148 = 0x44444444;
    events.clear();
    aoe2::pc::RenderManager *flagsOneResult = flagsOneManager.DeletingDestroy(1);
    Check(flagsOneResult == &flagsOneManager, "deleting destructor returns the object before freeing");
    CheckEvents({
        {EventKind::CleanupRenderSupport, nullptr},
        {EventKind::Release, reinterpret_cast<void *>(const_cast<char16_t *>(sharedBaseNameStorage.c_str()))},
        {EventKind::Release, reinterpret_cast<void *>(const_cast<char16_t *>(sharedBaseNameStorage.c_str()))},
        {EventKind::Free, &flagsOneManager},
    });
    Check(globalState.stateField144 == 0, "flags-one destruction clears global-state field +0x144");
    Check(globalState.stateField148 == 0, "flags-one destruction clears global-state field +0x148");

    std::cout << "PASS: RenderManager destructors 0x004187F0 and 0x00418810\n";
    return 0;
}
