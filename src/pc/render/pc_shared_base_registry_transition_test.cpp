// Behavior test for PC shared-base selection and deletion methods
// 0x00560320, 0x00560490, 0x00560510, and 0x005606B0.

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
    Activation,
    Notification,
    UpdateWindow,
    DeletingDestroy,
    ReleaseNode,
};

struct Event {
    EventKind kind;
    void *receiver;
    void *argument;
    std::uint32_t flags;
};

std::vector<Event> events;
std::uint32_t releaseCaptureCallCount;

void Record(
    EventKind kind,
    void *receiver,
    void *argument = nullptr,
    std::uint32_t flags = 0) {
    events.push_back({kind, receiver, argument, flags});
}

void Check(bool condition, const char *what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        throw 2;
    }
}

void CheckEvent(
    const Event &event,
    EventKind kind,
    void *receiver,
    void *argument,
    std::uint32_t flags,
    const char *what) {
    Check(event.kind == kind, what);
    Check(event.receiver == receiver, what);
    Check(event.argument == argument, what);
    Check(event.flags == flags, what);
}

void LinkCircular(
    SharedBaseRegistry &registry,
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

template <typename Callback>
void StoreCallback(void **vtable, std::size_t slotOffset, Callback callback) {
    static_assert(sizeof(Callback) >= sizeof(void *));
    alignas(Callback) unsigned char callbackStorage[sizeof(Callback)] = {};
    std::memcpy(callbackStorage, &callback, sizeof(callback));

    void *vtableEntry = nullptr;
    std::memcpy(&vtableEntry, callbackStorage, sizeof(vtableEntry));
    vtable[slotOffset / sizeof(void *)] = vtableEntry;
}

} // namespace

void SharedBaseObject::SharedBaseDeletingDestroyCallback(
    std::uint32_t flags) const {
    Record(
        EventKind::DeletingDestroy,
        const_cast<SharedBaseObject *>(this),
        nullptr,
        flags);
}

void SharedBaseObject::SharedBaseActivationCallback(
    std::uint32_t state) const {
    Record(
        EventKind::Activation,
        const_cast<SharedBaseObject *>(this),
        nullptr,
        state);
}

void SharedBaseObject::SharedBaseNotificationCallback(
    std::uint32_t argument) const {
    Record(
        EventKind::Notification,
        const_cast<SharedBaseObject *>(this),
        nullptr,
        argument);
}

extern "C" SharedBaseRegistry SharedBaseRegistry_007861B8 = {};
extern "C" void *WindowHandle_007911D8 = nullptr;
void *const kTestWindowHandle = reinterpret_cast<void *>(0x12345678);

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    Record(EventKind::ReleaseNode, pointer);
}

extern "C" std::int32_t PC_WINAPI Import_UpdateWindow_006352B4(void *window) {
    Record(EventKind::UpdateWindow, window);
    return 1;
}

extern "C" std::int32_t PC_WINAPI Import_ReleaseCapture_0063539C() {
    ++releaseCaptureCallCount;
    return 1;
}

int main() {
    WindowHandle_007911D8 = kTestWindowHandle;
    static_assert(offsetof(SharedBaseObject, vtablePointer) == 0x00);
    static_assert(offsetof(SharedBaseObject, field004) == 0x04);
    static_assert(offsetof(SharedBaseObject, field008) == 0x08);
    static_assert(offsetof(SharedBaseObject, capturedInput068) == 0x68);
    static_assert(offsetof(SharedBaseRegistry, reference004) == 0x04);
    static_assert(offsetof(SharedBaseRegistry, reference008) == 0x08);
    static_assert(offsetof(SharedBaseRegistry, reference00C) == 0x0C);
    static_assert(offsetof(SharedBaseRegistry, reference010) == 0x10);
    static_assert(offsetof(SharedBaseRegistry, sentinel014) == 0x14);
    static_assert(offsetof(SharedBaseRegistry, nodeCount018) == 0x18);

    constexpr std::size_t kSharedBaseVTableEntries = 0xD4 / sizeof(void *);

    SharedBaseRegistry registry{};
    SharedBaseRegistryNode sentinel{};
    SharedBaseRegistryNode noNode{};
    SharedBaseObject noObject{};
    noObject.sharedBaseName = u"valid-miss-name";
    LinkCircular(registry, sentinel, {&noNode}, {&noObject});
    void *postSelectionStorage = &registry;

    // 0x00560320, miss case: no selection event or state change occurs.
    SharedBaseObject retainedCurrent{};
    registry.reference004 = &retainedCurrent;
    registry.reference008 = &retainedCurrent;
    registry.reference00C = &retainedCurrent;
    Check(registry.SelectObjectByName(u"missing", postSelectionStorage) == 0,
          "0x00560320 returns zero for a missing name");
    Check(events.empty(), "0x00560320 makes no calls for a miss");
    Check(registry.reference004 == &retainedCurrent,
          "0x00560320 retains +0x04 for a miss");
    Check(registry.reference008 == &retainedCurrent,
          "0x00560320 retains +0x08 for a miss");
    Check(registry.reference00C == &retainedCurrent,
          "0x00560320 retains +0x0C for a miss");

    // 0x00560320 and 0x005606B0, hit case with an old object.
    SharedBaseObject oldObject{};
    SharedBaseObject candidate{};
    SharedBaseObject deletionObject{};
    SharedBaseRegistryNode candidateNode{};
    SharedBaseRegistryNode deletionNode{};
    candidate.sharedBaseName = u"candidate-screen";
    deletionObject.sharedBaseName = u"deletion-screen";
    LinkCircular(
        registry,
        sentinel,
        {&candidateNode, &deletionNode},
        {&candidate, &deletionObject});

    void *oldVtable[kSharedBaseVTableEntries] = {};
    void *candidateVtable[kSharedBaseVTableEntries] = {};
    StoreCallback(
        oldVtable,
        0xD0,
        &SharedBaseObject::SharedBaseActivationCallback);
    StoreCallback(
        candidateVtable,
        0xD0,
        &SharedBaseObject::SharedBaseActivationCallback);
    StoreCallback(
        candidateVtable,
        0x20,
        &SharedBaseObject::SharedBaseNotificationCallback);
    oldObject.vtablePointer = oldVtable;
    candidate.vtablePointer = candidateVtable;

    std::uint8_t capturedInputStorage = 0;
    retainedCurrent.capturedInput068 = &capturedInputStorage;
    SharedBaseRegistry_007861B8.reference004 = &retainedCurrent;

    registry.reference004 = &retainedCurrent;
    registry.reference008 = &candidate;
    registry.reference00C = &deletionObject;
    registry.reference010 = &oldObject;

    Check(registry.SelectObjectByName(u"candidate-screen", postSelectionStorage) == 1,
          "0x00560320 returns one after selecting the named object");
    Check(retainedCurrent.capturedInput068 == nullptr,
          "0x00560320 releases captured input from the old +0x04 object");
    Check(releaseCaptureCallCount == 1,
          "the old global active object calls ReleaseCapture once");
    Check(registry.reference008 == nullptr, "0x00560320 clears +0x08");
    // +0x0C is cleared before 0x00560490 copies the new object into it.
    Check(candidate.field004 == &oldObject,
          "0x005606B0 stores the old object at new object +0x04");
    Check(candidate.field008 == nullptr,
          "0x00560320 clears the prior +0x0C object before selection refresh");
    Check(registry.reference010 == &candidate,
          "0x005606B0 installs the new object at registry +0x10");
    Check(registry.reference00C == &candidate,
          "0x00560490 copies the new object to registry +0x0C");
    Check(registry.nodeCount018 == 2,
          "object selection preserves the registry node count");

    Check(events.size() == 4,
          "selection records old activation, new activation, notification, and update");
    if (events.size() == 4) {
        CheckEvent(
            events[0],
            EventKind::Activation,
            &oldObject,
            nullptr,
            0,
            "the old object is deactivated with state zero");
        CheckEvent(
            events[1],
            EventKind::Activation,
            &candidate,
            nullptr,
            1,
            "the new object is activated with state one");
        CheckEvent(
            events[2],
            EventKind::Notification,
            &candidate,
            nullptr,
            2,
            "the new object is notified with argument two");
        CheckEvent(
            events[3],
            EventKind::UpdateWindow,
            WindowHandle_007911D8,
            nullptr,
            0,
            "selection calls UpdateWindow with the global window handle");
    }

    // Hit case with no old selected object and a null transition argument.
    events.clear();
    registry.reference008 = &candidate;
    registry.reference00C = &deletionObject;
    registry.reference010 = nullptr;
    Check(registry.SelectObjectByName(u"candidate-screen", nullptr) == 1,
          "0x00560320 accepts a null old selected object");
    Check(candidate.field004 == nullptr,
          "0x005606B0 stores null at new object +0x04");
    Check(registry.reference00C == nullptr,
          "a null transition argument suppresses the selection refresh");
    Check(events.size() == 3,
          "null-old selection records new activation, notification, and update");
    if (events.size() == 3) {
        CheckEvent(
            events[0],
            EventKind::Activation,
            &candidate,
            nullptr,
            1,
            "no old object is deactivated in the null-old case");
        CheckEvent(
            events[1],
            EventKind::Notification,
            &candidate,
            nullptr,
            2,
            "the null-old case notifies the new object");
        CheckEvent(
            events[2],
            EventKind::UpdateWindow,
            WindowHandle_007911D8,
            nullptr,
            0,
            "the null-old case still updates the window");
    }

    // Direct coverage for 0x00560490.
    events.clear();
    registry.reference010 = &candidate;
    registry.reference00C = nullptr;
    registry.RefreshObjectSelection();
    Check(registry.reference00C == &candidate,
          "0x00560490 copies the selected object when +0x0C is null");
    Check(events.empty(),
          "0x00560490 makes no virtual or import calls for a null prior object");

    registry.reference00C = &candidate;
    registry.RefreshObjectSelection();
    Check(registry.reference00C == &candidate,
          "0x00560490 retains the selected object when it is already current");

    registry.reference00C = &deletionObject;
    registry.RefreshObjectSelection();
    Check(candidate.field008 == &deletionObject,
          "0x00560490 stores the prior object at current object +0x08");
    Check(registry.reference00C == &candidate,
          "0x00560490 replaces the prior object with the current object");

    // 0x00560510, miss cases.
    events.clear();
    registry.nodeCount018 = 3;
    Check(registry.DeleteObjectByName(nullptr) == 0,
          "0x00560510 returns zero for a null name");
    Check(registry.nodeCount018 == 3,
          "0x00560510 does not change the count for a null name");
    Check(registry.DeleteObjectByName(u"missing") == 0,
          "0x00560510 returns zero for a missing name");
    Check(registry.nodeCount018 == 3,
          "0x00560510 does not change the count for a miss");
    Check(events.empty(), "0x00560510 makes no calls for a miss");

    // 0x00560510, hit case.
    void *deletionVtable[1] = {};
    StoreCallback(
        deletionVtable,
        0x00,
        &SharedBaseObject::SharedBaseDeletingDestroyCallback);
    deletionObject.vtablePointer = deletionVtable;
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
          "0x00560510 invokes deleting destruction and releases the node");
    if (events.size() == 2) {
        CheckEvent(
            events[0],
            EventKind::DeletingDestroy,
            &deletionObject,
            nullptr,
            1,
            "0x00560510 invokes vtable slot zero with flags one");
        CheckEvent(
            events[1],
            EventKind::ReleaseNode,
            &deletionNode,
            nullptr,
            0,
            "0x00560510 releases the unlinked node");
    }

    events.clear();
    releaseCaptureCallCount = 0;
    SharedBaseRegistry_007861B8 = {};
    return 0;
}
