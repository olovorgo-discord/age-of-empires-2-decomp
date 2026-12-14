// Behavior test for PC callables 0x005AF0C0 and 0x0051DCB0.

#include "one_button_tech_tree.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace {

using aoe2::pc::OneButtonTechTreeScreen;
using aoe2::pc::OneButtonTechTreeScreenObject;
using aoe2::pc::SharedBaseObject;
using aoe2::pc::SharedBaseRegistry;
using aoe2::pc::SharedBaseRegistryNode;

enum class EventKind : std::uint8_t {
    Activation,
    Notification,
    UpdateWindow,
    Capture,
    DeletingDestroy,
    ReleaseNode,
    Command,
};

struct Event {
    EventKind kind;
    void *receiver;
    std::uint32_t first;
    std::uint32_t second;
};

std::vector<Event> events;
std::uint32_t releaseCaptureCallCount;
std::int32_t commandCallbackResult = 1;

void Record(
    EventKind kind,
    void *receiver,
    std::uint32_t first = 0,
    std::uint32_t second = 0) {
    events.push_back({kind, receiver, first, second});
}

void Check(bool condition, const char *what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        throw 2;
    }
}

void CheckEvent(
    std::size_t index,
    EventKind kind,
    void *receiver,
    std::uint32_t first,
    std::uint32_t second,
    const char *what) {
    Check(index < events.size(), what);
    if (index >= events.size()) {
        return;
    }
    Check(events[index].kind == kind, what);
    Check(events[index].receiver == receiver, what);
    Check(events[index].first == first, what);
    Check(events[index].second == second, what);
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

} // namespace

void SharedBaseObject::SharedBaseDeletingDestroyCallback(
    std::uint32_t flags) const {
    Record(
        EventKind::DeletingDestroy,
        const_cast<SharedBaseObject *>(this),
        flags);
}

void SharedBaseObject::SharedBaseActivationCallback(
    std::uint32_t state) const {
    Record(
        EventKind::Activation,
        const_cast<SharedBaseObject *>(this),
        state);
}

void SharedBaseObject::SharedBaseNotificationCallback(
    std::uint32_t argument) const {
    Record(
        EventKind::Notification,
        const_cast<SharedBaseObject *>(this),
        argument);
}

std::int32_t OneButtonTechTreeScreenObject::CommandCallback(
    std::uint32_t command,
    std::uint32_t argument) const {
    Record(
        EventKind::Command,
        const_cast<OneButtonTechTreeScreenObject *>(this),
        command,
        argument);
    return commandCallbackResult;
}

extern "C" SharedBaseRegistry SharedBaseRegistry_007861B8 = {};
extern "C" void *WindowHandle_007911D8 = nullptr;
// Original shared-base name data address: 0x0066F310.
extern "C" const char16_t OneButtonTechTreeScreenName_0066F310[] =
    u"One Button Tech Tree Screen";
void *const kTestWindowHandle = reinterpret_cast<void *>(0x87654321);

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    Record(EventKind::ReleaseNode, pointer);
}

extern "C" std::int32_t PC_WINAPI Import_UpdateWindow_006352B4(void *window) {
    static_cast<void>(window);
    Record(EventKind::UpdateWindow, window);
    return 1;
}

extern "C" std::int32_t PC_WINAPI Import_ReleaseCapture_0063539C() {
    ++releaseCaptureCallCount;
    Record(EventKind::Capture, nullptr);
    return 1;
}

int main() {
    WindowHandle_007911D8 = kTestWindowHandle;
    static_assert(offsetof(OneButtonTechTreeScreen, screenObject) == 0x80C);
    static_assert(sizeof(OneButtonTechTreeScreenObject) == sizeof(SharedBaseObject));
    static_assert(sizeof(SharedBaseObject) == 0xF8);

    constexpr std::uint32_t kSpecialCommand = 0x17D3;
    constexpr std::uint32_t kArgument = 0x5678;
    constexpr std::size_t kSharedBaseVTableEntries = 0xD4 / sizeof(void *);

    SharedBaseRegistry registry{};
    SharedBaseRegistryNode sentinel{};
    SharedBaseObject oldCurrent{};
    SharedBaseObject oldSelected{};
    SharedBaseObject oneButton{};
    SharedBaseRegistryNode screenNode{};
    SharedBaseRegistryNode oneButtonNode{};

    OneButtonTechTreeScreenObject screen{};
    screen.sharedBaseName = u"active-tech-tree";
    oneButton.sharedBaseName = OneButtonTechTreeScreenName_0066F310;
    LinkCircular(
        registry,
        sentinel,
        {&screenNode, &oneButtonNode},
        {&screen, &oneButton});

    void *oldSelectedVtable[kSharedBaseVTableEntries] = {};
    StoreCallback(
        oldSelectedVtable,
        0xD0,
        &SharedBaseObject::SharedBaseActivationCallback);
    oldSelected.vtablePointer = oldSelectedVtable;

    void *screenVtable[kSharedBaseVTableEntries] = {};
    StoreCallback(
        screenVtable,
        0xD0,
        &SharedBaseObject::SharedBaseActivationCallback);
    StoreCallback(
        screenVtable,
        0x20,
        &SharedBaseObject::SharedBaseNotificationCallback);
    StoreCallback(
        screenVtable,
        0x64,
        &OneButtonTechTreeScreenObject::CommandCallback);
    screen.vtablePointer = screenVtable;

    void *oneButtonVtable[1] = {};
    StoreCallback(
        oneButtonVtable,
        0x00,
        &SharedBaseObject::SharedBaseDeletingDestroyCallback);
    oneButton.vtablePointer = oneButtonVtable;

    std::uint8_t capturedInputStorage = 0;
    oldCurrent.capturedInput068 = &capturedInputStorage;
    registry.reference004 = &oldCurrent;
    registry.reference010 = &oldSelected;
    SharedBaseRegistry_007861B8 = registry;

    OneButtonTechTreeScreen owner{};
    owner.screenObject = &screen;
    std::int32_t result = owner.DispatchCommand(kSpecialCommand, kArgument);
    Check(result == 1, "successful vtable command handling returns one");
    Check(oldCurrent.capturedInput068 == nullptr,
          "special command releases the old captured input");
    Check(releaseCaptureCallCount == 1,
          "special command releases Win32 capture exactly once");
    Check(screen.field004 == &oldSelected,
          "special command stores the old selected object at screen +0x04");
    Check(SharedBaseRegistry_007861B8.reference010 == &screen,
          "special command installs the screen at registry +0x10");
    Check(SharedBaseRegistry_007861B8.reference008 == nullptr,
          "special command clears registry +0x08");
    Check(SharedBaseRegistry_007861B8.reference00C == nullptr,
          "null transition argument suppresses secondary-selection refresh");
    Check(SharedBaseRegistry_007861B8.nodeCount018 == 1,
          "special command deletes the technology-tree registry entry");
    Check(sentinel.next == &screenNode,
          "technology-tree deletion repairs the sentinel forward link");
    Check(screenNode.next == &sentinel,
          "technology-tree deletion repairs the screen node forward link");

    Check(events.size() == 8,
          "special command records capture, activation, notification, update, deletion, release, and command events");
    CheckEvent(0, EventKind::Capture, nullptr, 0, 0, "special command captures input first");
    CheckEvent(1, EventKind::Activation, &oldSelected, 0, 0, "old screen is deactivated with state zero");
    CheckEvent(2, EventKind::Activation, &screen, 1, 0, "new screen is activated with state one");
    CheckEvent(3, EventKind::Notification, &screen, 2, 0, "new screen is notified with argument two");
    CheckEvent(4, EventKind::UpdateWindow, kTestWindowHandle, 0, 0, "selection calls UpdateWindow with the global window handle");
    CheckEvent(5, EventKind::DeletingDestroy, &oneButton, 1, 0, "technology-tree object is deleting-destroyed with flags one");
    CheckEvent(6, EventKind::ReleaseNode, &oneButtonNode, 0, 0, "technology-tree node is released");
    CheckEvent(7, EventKind::Command, &screen, kSpecialCommand, kArgument, "screen vtable slot +0x64 receives command and argument");

    commandCallbackResult = 0;
    events.clear();
    result = owner.DispatchCommand(0x1234, 0x8765);
    Check(result == 0, "zero vtable result falls through to the zero-return fallback");
    Check(events.size() == 1,
          "non-special command records only vtable dispatch");
    CheckEvent(0, EventKind::Command, &screen, 0x1234, 0x8765, "non-special command reaches vtable slot +0x64");
    Check(SharedBaseRegistry_007861B8.nodeCount018 == 1,
          "non-special command does not delete another registry entry");

    owner.screenObject = nullptr;
    events.clear();
    result = owner.DispatchCommand(0x9999, 0x4321);
    Check(result == 0, "null screen object reaches the zero-return fallback");
    Check(events.empty(), "null screen object records no vtable dispatch");

    events.clear();
    result = owner.DispatchCommandFallback(0xABCD, 0xEF01);
    Check(result == 0, "fallback 0x0051DCB0 returns zero");
    Check(events.empty(), "direct fallback 0x0051DCB0 call records no event");

    events.clear();
    releaseCaptureCallCount = 0;
    SharedBaseRegistry_007861B8 = {};
    return 0;
}
