// Behavior test for PC shared-base registry methods 0x00560320 and
// 0x00560510. The object-selection call at 0x005606B0 remains an explicit
// address-named dependency until that method is reconstructed.

#include "render.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace {

using aoe2::pc::SharedBaseObject;
using aoe2::pc::SharedBaseRegistry;
using aoe2::pc::SharedBaseRegistryNode;

enum class EventKind : std::uint8_t {
    Select,
    DeletingDestroy,
    ReleaseNode,
    ReleaseCapture,
};

struct Event {
    EventKind kind;
    void *receiver;
    SharedBaseObject *object;
    void *postSelection;
    std::uint32_t flags;
};

std::vector<Event> events;
std::uint32_t releaseCaptureCallCount;

void Record(EventKind kind, void *receiver, SharedBaseObject *object = nullptr,
            void *postSelection = nullptr, std::uint32_t flags = 0) {
    events.push_back({kind, receiver, object, postSelection, flags});
}

void Check(bool condition, const char *what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        throw 2;
    }
}

void LinkCircular(SharedBaseRegistry &registry,
                  SharedBaseRegistryNode &sentinel,
                  std::initializer_list<SharedBaseRegistryNode *> nodes,
                  std::initializer_list<SharedBaseObject *> objects) {
    const auto *node = nodes.begin();
    const auto *object = objects.begin();
    registry = {};
    sentinel = {};

    SharedBaseRegistryNode *previous = &sentinel;
    std::int32_t count = 0;
    for (; node != nodes.end(); ++node, ++object, ++count) {
        **node = {};
        (*node)->object = *object;
        (*node)->previous = previous;
        previous->next = *node;
        previous = *node;
    }
    previous->next = &sentinel;
    sentinel.previous = previous;
    registry.sentinel014 = &sentinel;
    registry.nodeCount018 = count;
}

void ResetGlobals(SharedBaseRegistry &globalRegistry) {
    events.clear();
    releaseCaptureCallCount = 0;
    globalRegistry = {};
}

} // namespace

void aoe2::pc::SharedBaseObject::SharedBaseDeletingDestroyCallback(
    std::uint32_t flags) const {
    Record(EventKind::DeletingDestroy,
           const_cast<SharedBaseObject *>(this),
           nullptr,
           nullptr,
           flags);
}

extern "C" aoe2::pc::SharedBaseRegistry SharedBaseRegistry_007861B8 = {};

extern "C" void SelectSharedBaseObject_005606B0(
    aoe2::pc::SharedBaseRegistry *self,
    aoe2::pc::SharedBaseObject *object,
    void *postSelection) {
    Record(EventKind::Select, self, object, postSelection);
}

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    Record(EventKind::ReleaseNode, pointer);
}

extern "C" std::int32_t PC_WINAPI Import_ReleaseCapture_0063539C() {
    ++releaseCaptureCallCount;
    return 1;
}

int main() {
    static_assert(offsetof(aoe2::pc::SharedBaseObject, capturedInput068) == 0x68);
    static_assert(offsetof(aoe2::pc::SharedBaseRegistry, reference004) == 0x04);
    static_assert(offsetof(aoe2::pc::SharedBaseRegistry, reference008) == 0x08);
    static_assert(offsetof(aoe2::pc::SharedBaseRegistry, reference00C) == 0x0C);
    static_assert(offsetof(aoe2::pc::SharedBaseRegistry, sentinel014) == 0x14);
    static_assert(offsetof(aoe2::pc::SharedBaseRegistry, nodeCount018) == 0x18);

    std::initializer_list<SharedBaseRegistryNode *> noNodes{};
    std::initializer_list<aoe2::pc::SharedBaseObject *> noObjects{};
    aoe2::pc::SharedBaseRegistry registry{};
    aoe2::pc::SharedBaseRegistryNode sentinel{};
    LinkCircular(registry, sentinel, noNodes, noObjects);
    void *postSelectionStorage = &registry;

    // 0x00560320, miss case: no selected-object dependency call and no state
    // change is made.
    aoe2::pc::SharedBaseObject retainedCurrent{};
    registry.reference004 = &retainedCurrent;
    registry.reference008 = &retainedCurrent;
    registry.reference00C = &retainedCurrent;
    Check(registry.SelectObjectByName(u"missing", postSelectionStorage) == 0,
          "0x00560320 returns zero for a missing name");
    Check(events.empty(), "0x00560320 makes no dependency call for a miss");
    Check(registry.reference004 == &retainedCurrent,
          "0x00560320 retains +0x04 for a miss");
    Check(registry.reference008 == &retainedCurrent,
          "0x00560320 retains +0x08 for a miss");
    Check(registry.reference00C == &retainedCurrent,
          "0x00560320 retains +0x0C for a miss");

    // Hit case: the existing +0x04 object releases captured input, +0x0C and
    // +0x08 are cleared, and the looked-up object reaches 0x005606B0.
    aoe2::pc::SharedBaseObject candidate{};
    aoe2::pc::SharedBaseObject deletionObject{};
    aoe2::pc::SharedBaseRegistryNode candidateNode{};
    aoe2::pc::SharedBaseRegistryNode deletionNode{};
    candidate.sharedBaseName = u"candidate-screen";
    deletionObject.sharedBaseName = u"deletion-screen";
    LinkCircular(registry, sentinel, {&candidateNode, &deletionNode},
                 {&candidate, &deletionObject});

    std::uint8_t capturedInputStorage = 0;
    retainedCurrent.capturedInput068 = &capturedInputStorage;
    SharedBaseRegistry_007861B8.reference004 = &retainedCurrent;

    SharedBaseObject *reference008Value =
        reinterpret_cast<SharedBaseObject *>(&candidateNode);
    SharedBaseObject *reference00CValue =
        reinterpret_cast<SharedBaseObject *>(&deletionNode);
    registry.reference004 = &retainedCurrent;
    registry.reference008 = reference008Value;
    registry.reference00C = reference00CValue;

    Check(registry.SelectObjectByName(u"candidate-screen", postSelectionStorage) == 1,
          "0x00560320 returns one after selecting the named object");
    Check(retainedCurrent.capturedInput068 == nullptr,
          "0x00560320 releases captured input from the old +0x04 object");
    Check(releaseCaptureCallCount == 1,
          "the global old object is the active object and calls ReleaseCapture");
    Check(registry.reference008 == nullptr, "0x00560320 clears +0x08");
    Check(registry.reference00C == nullptr, "0x00560320 clears +0x0C");
    Check(registry.nodeCount018 == 2, "0x00560320 preserves the node count");
    Check(events.size() == 1, "0x00560320 calls the selection dependency once");
    if (!events.empty()) {
        Check(events[0].kind == EventKind::Select,
              "0x00560320 records a selection dependency event");
        Check(events[0].receiver == &registry,
              "0x00560320 passes the registry receiver to 0x005606B0");
        Check(events[0].object == &candidate,
              "0x00560320 passes the named node object to 0x005606B0");
        Check(events[0].postSelection == postSelectionStorage,
              "0x00560320 forwards its second argument to 0x005606B0");
    }

    // A null current object must not call into captured-input cleanup.
    events.clear();
    registry.reference004 = nullptr;
    registry.reference008 = reference008Value;
    registry.reference00C = reference00CValue;
    Check(registry.SelectObjectByName(u"candidate-screen", nullptr) == 1,
          "0x00560320 accepts a null current object");
    Check(events.size() == 1 &&
              events[0].kind == EventKind::Select &&
              events[0].object == &candidate &&
              events[0].postSelection == nullptr,
          "0x00560320 forwards a null second argument");

    // 0x00560510, miss cases.
    registry.nodeCount018 = 3;
    Check(registry.DeleteObjectByName(nullptr) == 0,
          "0x00560510 returns zero for a null name");
    Check(registry.nodeCount018 == 3,
          "0x00560510 does not change the count for a null name");
    events.clear();
    Check(registry.DeleteObjectByName(u"missing") == 0,
          "0x00560510 returns zero for a missing name");
    Check(registry.nodeCount018 == 3,
          "0x00560510 does not change the count for a miss");
    Check(events.empty(), "0x00560510 makes no calls for a miss");

    // Hit case: decrement first, unlink, invoke vtable slot zero with flags
    // one, and release the node.
    auto deletingDestroyCallback =
        &SharedBaseObject::SharedBaseDeletingDestroyCallback;
    static_assert(sizeof(deletingDestroyCallback) == sizeof(void *));
    void *deletingDestroyCallbackStorage = nullptr;
    std::memcpy(&deletingDestroyCallbackStorage,
                &deletingDestroyCallback,
                sizeof(deletingDestroyCallbackStorage));
    void *vtableStorage[1] = {deletingDestroyCallbackStorage};
    deletionObject.vtablePointer = vtableStorage;
    events.clear();
    Check(registry.DeleteObjectByName(u"deletion-screen") == 1,
          "0x00560510 returns one after deleting the named object");
    Check(registry.nodeCount018 == 2,
          "0x00560510 decrements the node count once");
    Check(sentinel.next == &candidateNode,
          "0x00560510 repairs the sentinel forward link");
    Check(candidateNode.previous == &sentinel,
          "0x00560510 repairs the preceding node's backward link");
    Check(events.size() == 2,
          "0x00560510 invokes the deleting destructor and releases the node");
    if (events.size() == 2) {
        Check(events[0].kind == EventKind::DeletingDestroy &&
                  events[0].receiver == &deletionObject &&
                  events[0].flags == 1,
              "0x00560510 invokes vtable slot zero with flags one");
        Check(events[1].kind == EventKind::ReleaseNode &&
                  events[1].receiver == &deletionNode,
              "0x00560510 releases the unlinked node");
    }

    ResetGlobals(SharedBaseRegistry_007861B8);
    return 0;
}
