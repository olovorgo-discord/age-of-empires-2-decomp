// Behavior test for PC technology-tree state callables 0x00447950,
// 0x0058F550, 0x005D92E0, 0x005EAE80, 0x005EAE90, 0x005E7380, 0x005E7450,
// and 0x005B1960.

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
using aoe2::pc::TechnologyTreeCatalog;
using aoe2::pc::TechnologyTreeEntry;
using aoe2::pc::TechnologyTreeQueryObject;
using aoe2::pc::TechnologyTreeStateObject;

enum class EventKind : std::uint8_t {
    StateCallback,
    Activation,
    Notification,
    UpdateWindow,
    Capture,
    DeletingDestroy,
    ReleaseNode,
};

struct Event {
    EventKind kind;
    void *receiver;
    std::int64_t first;
    std::int64_t second;
    std::int64_t third;
    std::int64_t fourth;
    std::int64_t fifth;
};

std::vector<Event> events;
std::uint32_t releaseCaptureCallCount;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        throw 2;
    }
}

void Record(EventKind kind,
            void *receiver,
            std::int64_t first = 0,
            std::int64_t second = 0,
            std::int64_t third = 0,
            std::int64_t fourth = 0,
            std::int64_t fifth = 0) {
    events.push_back({kind, receiver, first, second, third, fourth, fifth});
}

void CheckEvent(
    std::size_t index,
    EventKind kind,
    void *receiver,
    std::int64_t first,
    std::int64_t second,
    std::int64_t third,
    std::int64_t fourth,
    std::int64_t fifth,
    const char *what) {
    Check(index < events.size(), what);
    if (index >= events.size()) {
        return;
    }
    Check(events[index].kind == kind, what);
    Check(events[index].receiver == receiver, what);
    Check(events[index].first == first, what);
    Check(events[index].second == second, what);
    Check(events[index].third == third, what);
    Check(events[index].fourth == fourth, what);
    Check(events[index].fifth == fifth, what);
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

void TechnologyTreeStateObject::StateCallback() {
    Record(EventKind::StateCallback, this);
}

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

extern "C" SharedBaseRegistry SharedBaseRegistry_007861B8 = {};
extern "C" TechnologyTreeStateObject *TechnologyTreeStatePointer_007912A0 = nullptr;
extern "C" void *WindowHandle_007911D8 = nullptr;
extern "C" const char16_t OneButtonTechTreeScreenName_0066F310[] =
    u"One Button Tech Tree Screen";

void TestCatalog() {
    TechnologyTreeEntry group0Entries[2]{};
    group0Entries[0] = {0x11111111, {}, 0x22, 0x33, 0x44, 0};
    group0Entries[1] = {0x22222222, {}, 0x23, 0x34, 0x45, 0};

    TechnologyTreeEntry *group0 = group0Entries;
    TechnologyTreeEntry *emptyGroup = nullptr;
    const std::int32_t groupCounts[2] = {2, 0};
    TechnologyTreeEntry *const groups[2] = {group0, emptyGroup};
    TechnologyTreeCatalog catalog{};
    catalog.groupCount = 2;
    catalog.groups00C = groups;
    catalog.groupCounts010 = groupCounts;

    Check(catalog.FindEntry(-1, 0, 0, 0, 0) == -1,
          "negative group returns -1");
    Check(catalog.FindEntry(2, 0, 0, 0, 0) == -1,
          "group index equal to count returns -1");
    Check(catalog.FindEntry(1, 0, 0, 0, 0) == -1,
          "empty group returns -1");
    Check(catalog.FindEntry(0, 0x22222222, 0x23, 0x34, 0x45) == 1,
          "matching second entry returns index one");
    Check(catalog.FindEntry(0, 0x11111111, 0x21, 0x33, 0x44) == -1,
          "first byte mismatch returns -1");
    Check(catalog.FindEntry(0, 0x11111111, 0x22, 0x35, 0x44) == -1,
          "second byte mismatch returns -1");
    Check(catalog.FindEntry(0, 0x11111111, 0x22, 0x33, 0x46) == -1,
          "third byte mismatch returns -1");
    Check(events.empty(), "catalog search does not invoke state callbacks");
}

void TestStatePredicatesAndRefresh() {
    TechnologyTreeQueryObject query{};
    query.state1E3C = 4;
    Check(query.IsState4() == 1, "0x005D92E0 returns one for state four");
    query.state1E3C = 5;
    Check(query.IsState4() == 0, "0x005D92E0 returns zero for other state");

    TechnologyTreeStateObject state{};
    state.vtablePointer = nullptr;
    state.query1B8 = &query;
    state.field9B1 = 0xA1;
    state.field9B2 = 0xA2;
    state.catalog12AC = nullptr;
    state.mode1E0 = 0;
    Check(state.GetField9B1() == 0xA1,
          "0x005EAE80 returns the byte at +0x9B1");
    Check(state.GetField9B2() == 0xA2,
          "0x005EAE90 returns the byte at +0x9B2");

    state.mode1E0 = 7;
    Check(state.RefreshIfAllowed(1) == 0,
          "0x005E7380 returns zero when mode +0x1E0 is seven");

    state.mode1E0 = 0;
    state.field9B2 = 0;
    Check(state.RefreshIfAllowed(0) == 0,
          "0x005E7380 returns zero when force is zero and +0x9B2 is zero");
    Check(state.RefreshIfAllowed(1) == 0,
          "force cannot refresh when +0x9B2 is zero and query is not queried");

    state.field9B2 = 1;
    Check(state.RefreshIfAllowed(0) == 0,
          "query state five returns zero through 0x005E7380");
    query.state1E3C = 4;
    Check(state.RefreshIfAllowed(0) == 1,
          "0x005E7380 queries +0x1B8 and returns one for state four");

    Check(events.empty(), "predicate and refresh-gate probes record no events");
}

void TestStateUpdate() {
    TechnologyTreeQueryObject query{};
    query.state1E3C = 4;
    TechnologyTreeStateObject state{};
    void *stateVtable[0x20 / sizeof(void *)] = {};
    StoreCallback(
        stateVtable,
        0x18,
        &TechnologyTreeStateObject::StateCallback);
    state.vtablePointer = stateVtable;
    state.query1B8 = &query;
    state.fieldB44 = 1;
    state.fieldB48 = 0x888;

    state.UpdateFieldB44(1, 0x999);
    Check(state.fieldB44 == 1,
          "0x005E7450 stores the refresh result at +0xB44");
    Check(state.fieldB48 == 0x888,
          "0x005E7450 preserves +0xB48 when previous equals result");
    Check(events.empty(),
          "0x005E7450 does not call slot +0x18 when previous equals result");

    state.UpdateFieldB44(0, 0xAAA);
    Check(state.fieldB44 == 1, "0x005E7450 stores the refresh result at +0xB44");
    Check(state.fieldB48 == 0,
          "0x005E7450 clears +0xB48 when previous is zero");
    Check(events.size() == 1, "0x005E7450 calls vtable slot +0x18 once");
    CheckEvent(0, EventKind::StateCallback, &state, 0, 0, 0, 0, 0,
               "slot +0x18 receives the state object");
    events.clear();

    state.UpdateFieldB44(0x123, 0xBBB);
    Check(state.fieldB44 == 1,
          "0x005E7450 stores a non-zero refresh result at +0xB44");
    Check(state.fieldB48 == 0xBBB,
          "0x005E7450 stores the second argument at +0xB48 for non-zero previous");
    Check(events.size() == 1, "non-zero previous triggers slot +0x18 once");
}

void TestStateCommand() {
    constexpr std::uint32_t kMatchingCommand = 0x001C;
    constexpr std::uint32_t kUnusedArgument = 0xDEADBEEF;
    constexpr std::uint32_t kMatch00C = 0xAA;
    constexpr std::uint32_t kMatch010 = 0xBB;
    constexpr std::uint32_t kMatch014 = 0xCC;
    constexpr std::int32_t kCategory = 0x2B;
    constexpr std::size_t kSharedBaseVTableEntries = 0xD4 / sizeof(void *);

    TechnologyTreeEntry entries[0x2C]{};
    entries[kCategory] = {
        static_cast<std::int32_t>(kMatchingCommand),
        {},
        static_cast<std::uint8_t>(kMatch010),
        static_cast<std::uint8_t>(kMatch00C),
        static_cast<std::uint8_t>(kMatch014),
        0};
    TechnologyTreeEntry *group1 = entries;
    TechnologyTreeEntry *const groups[2] = {nullptr, group1};
    const std::int32_t groupCounts[2] = {0, 0x2C};
    TechnologyTreeCatalog catalog{};
    catalog.groupCount = 2;
    catalog.groups00C = groups;
    catalog.groupCounts010 = groupCounts;

    TechnologyTreeQueryObject query{};
    query.state1E3C = 4;

    TechnologyTreeStateObject state{};
    void *stateVtable[0x20 / sizeof(void *)] = {};
    StoreCallback(
        stateVtable,
        0x18,
        &TechnologyTreeStateObject::StateCallback);
    state.vtablePointer = stateVtable;
    state.query1B8 = &query;
    state.catalog12AC = &catalog;
    state.mode1E0 = 0;
    state.field9B1 = 1;
    state.field9B2 = 1;
    state.fieldB44 = 0;

    OneButtonTechTreeScreenObject screen{};
    screen.sharedBaseName = u"active-tech-tree";
    SharedBaseObject oldCurrent{};
    SharedBaseObject technologyTree{};
    SharedBaseRegistryNode screenNode{};
    SharedBaseRegistryNode technologyTreeNode{};
    technologyTree.sharedBaseName = OneButtonTechTreeScreenName_0066F310;

    void *oldCurrentVtable[kSharedBaseVTableEntries] = {};
    void *screenVtable[kSharedBaseVTableEntries] = {};
    void *technologyTreeVtable[1] = {};
    StoreCallback(
        oldCurrentVtable,
        0xD0,
        &SharedBaseObject::SharedBaseActivationCallback);
    StoreCallback(
        screenVtable,
        0xD0,
        &SharedBaseObject::SharedBaseActivationCallback);
    StoreCallback(
        screenVtable,
        0x20,
        &SharedBaseObject::SharedBaseNotificationCallback);
    StoreCallback(
        technologyTreeVtable,
        0x00,
        &SharedBaseObject::SharedBaseDeletingDestroyCallback);
    oldCurrent.vtablePointer = oldCurrentVtable;
    screen.vtablePointer = screenVtable;
    technologyTree.vtablePointer = technologyTreeVtable;

    std::uint8_t capturedInput = 0;
    oldCurrent.capturedInput068 = &capturedInput;
    SharedBaseRegistry registry{};
    SharedBaseRegistryNode sentinel{};
    LinkCircular(
        registry,
        sentinel,
        {&screenNode, &technologyTreeNode},
        {&screen, &technologyTree});
    registry.reference004 = &oldCurrent;
    registry.reference008 = &oldCurrent;
    registry.reference00C = &oldCurrent;
    registry.reference010 = &oldCurrent;
    SharedBaseRegistry_007861B8 = registry;
    TechnologyTreeStatePointer_007912A0 = &state;
    WindowHandle_007911D8 = reinterpret_cast<void *>(0x55667788);

    OneButtonTechTreeScreen owner{};
    owner.screenObject = &screen;
    releaseCaptureCallCount = 0;
    events.clear();
    const std::int32_t result = owner.HandleCommand(
        kMatchingCommand,
        kUnusedArgument,
        kMatch00C,
        kMatch010,
        kMatch014);
    Check(result == 0, "0x005B1960 always returns zero");
    Check(state.fieldB44 == 1,
          "0x005B1960 refreshes state through 0x005E7450 for category 0x2B");
    Check(state.fieldB48 == 0,
          "0x005B1960 clears +0xB48 when the previous state is zero");
    Check(oldCurrent.capturedInput068 == nullptr,
          "0x005B1960 releases captured input before screen selection");
    Check(releaseCaptureCallCount == 1,
          "0x005B1960 causes one ReleaseCapture call");
    Check(screen.field004 == &oldCurrent,
          "0x005B1960 stores the old object at screen +0x04");
    Check(SharedBaseRegistry_007861B8.reference010 == &screen,
          "0x005B1960 installs the screen at registry +0x10");
    Check(SharedBaseRegistry_007861B8.nodeCount018 == 1,
          "0x005B1960 deletes the technology-tree registry entry");
    Check(events.size() == 8,
          "category 0x2B records state, capture, activation, notification,"
          " update-window, and deletion events");

    CheckEvent(0, EventKind::StateCallback, &state, 0, 0, 0, 0, 0,
               "state update precedes registry selection");
    CheckEvent(1, EventKind::Capture, nullptr, 0, 0, 0, 0, 0,
               "captured input is released before selection");
    CheckEvent(2, EventKind::Activation, &oldCurrent, 0, 0, 0, 0, 0,
               "the old object is deactivated with state zero");
    CheckEvent(3, EventKind::Activation, &screen, 1, 0, 0, 0, 0,
               "the screen is activated with state one");
    CheckEvent(4, EventKind::Notification, &screen, 2, 0, 0, 0, 0,
               "the screen is notified with argument two");
    CheckEvent(5, EventKind::UpdateWindow,
               reinterpret_cast<void *>(0x55667788), 0, 0, 0, 0, 0,
               "selection calls UpdateWindow with the global window handle");
    CheckEvent(6, EventKind::DeletingDestroy, &technologyTree, 1, 0, 0, 0, 0,
               "the technology-tree object is destroyed with flags one");
    CheckEvent(7, EventKind::ReleaseNode, &technologyTreeNode, 0, 0, 0, 0, 0,
               "the technology-tree registry node is released");

    // Command 0x1B takes the same state and selection path only when the
    // catalog result is not category 0x2B.
    state.fieldB44 = 0;
    state.fieldB48 = 0;
    oldCurrent = {};
    oldCurrent.vtablePointer = oldCurrentVtable;
    oldCurrent.capturedInput068 = &capturedInput;
    screen = {};
    screen.vtablePointer = screenVtable;
    screen.sharedBaseName = u"active-tech-tree";
    technologyTree = {};
    technologyTree.vtablePointer = technologyTreeVtable;
    technologyTree.sharedBaseName = OneButtonTechTreeScreenName_0066F310;
    LinkCircular(
        registry,
        sentinel,
        {&screenNode, &technologyTreeNode},
        {&screen, &technologyTree});
    registry.reference004 = &oldCurrent;
    registry.reference008 = &oldCurrent;
    registry.reference00C = &oldCurrent;
    registry.reference010 = &oldCurrent;
    SharedBaseRegistry_007861B8 = registry;
    releaseCaptureCallCount = 0;
    events.clear();
    const std::int32_t commandBranchResult = owner.HandleCommand(
        0x001B,
        kUnusedArgument,
        kMatch00C,
        kMatch010,
        kMatch014);
    Check(commandBranchResult == 0,
          "command 0x1B also returns zero through 0x005B1960");
    Check(entries[kCategory].match000 == static_cast<std::int32_t>(kMatchingCommand),
          "command 0x1B does not match the category-0x2B entry");
    Check(state.fieldB44 == 1,
          "command 0x1B refreshes state when the category is not 0x2B");
    Check(events.size() == 8,
          "command 0x1B records the same state, selection, and deletion path");

    // Neither category 0x2B nor command 0x1B applies, so no mutable state
    // changes and no registry call is made.
    state.fieldB44 = 0x1357;
    state.fieldB48 = 0x2468;
    events.clear();
    const std::int32_t noOpResult = owner.HandleCommand(
        0x9999,
        kUnusedArgument,
        kMatch00C,
        kMatch010,
        kMatch014);
    Check(noOpResult == 0, "the no-op path still returns zero");
    Check(state.fieldB44 == 0x1357,
          "0x005B1960 preserves +0xB44 on the no-op path");
    Check(state.fieldB48 == 0x2468,
          "0x005B1960 preserves +0xB48 on the no-op path");
    Check(events.empty(), "the no-op path makes no state or registry calls");
}

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    Record(EventKind::ReleaseNode, pointer);
}

extern "C" std::int32_t PC_WINAPI Import_UpdateWindow_006352B4(void *window) {
    Record(EventKind::UpdateWindow, window);
    return 1;
}

extern "C" std::int32_t PC_WINAPI Import_ReleaseCapture_0063539C() {
    ++releaseCaptureCallCount;
    Record(EventKind::Capture, nullptr);
    return 1;
}

int main() {
    TestCatalog();
    TestStatePredicatesAndRefresh();
    TestStateUpdate();
    TestStateCommand();

    static_assert(offsetof(TechnologyTreeEntry, match000) == 0x00);
    static_assert(offsetof(TechnologyTreeEntry, match008) == 0x08);
    static_assert(offsetof(TechnologyTreeEntry, match009) == 0x09);
    static_assert(offsetof(TechnologyTreeEntry, match00A) == 0x0A);
    static_assert(sizeof(TechnologyTreeEntry) == 0x0C);
    static_assert(offsetof(TechnologyTreeCatalog, groupCount) == 0x08);
    static_assert(offsetof(TechnologyTreeCatalog, groups00C) == 0x0C);
    static_assert(offsetof(TechnologyTreeCatalog, groupCounts010) == 0x10);
    static_assert(offsetof(TechnologyTreeQueryObject, state1E3C) == 0x1E3C);
    static_assert(offsetof(TechnologyTreeStateObject, query1B8) == 0x1B8);
    static_assert(offsetof(TechnologyTreeStateObject, field9B1) == 0x9B1);
    static_assert(offsetof(TechnologyTreeStateObject, field9B2) == 0x9B2);
    static_assert(offsetof(TechnologyTreeStateObject, fieldB44) == 0xB44);
    static_assert(offsetof(TechnologyTreeStateObject, fieldB48) == 0xB48);
    static_assert(offsetof(TechnologyTreeStateObject, catalog12AC) == 0x12AC);
    static_assert(offsetof(TechnologyTreeStateObject, lookupOwner424) == 0x424);
    static_assert(offsetof(TechnologyTreeStateObject, mode1E0) == 0x1E0);

    events.clear();
    return 0;
}
