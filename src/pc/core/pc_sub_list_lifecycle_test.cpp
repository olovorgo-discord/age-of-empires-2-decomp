// Native behavior coverage for 0x005FD970, 0x005FD970's setup callees,
// 0x005FD9B0, 0x005FD9D0, 0x005FDA00, 0x005FDA30, and 0x005FDB90.

#include "sub_list.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kFill = 0xA5;
constexpr std::uint32_t kNegativeOne = 0xFFFFFFFFu;
void *kSubListVtable = reinterpret_cast<void *>(0x00649908);

struct Event {
    std::string kind;
    void *self;
    void *argument04;
    void *argument08;
    std::uint32_t deletingFlags;
};

std::vector<Event> events;

void Record(const std::string &kind, void *self, void *argument04 = nullptr, void *argument08 = nullptr, std::uint32_t deletingFlags = 0) {
    events.push_back({kind, self, argument04, argument08, deletingFlags});
}

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void Seed(SubList &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kFill);
}

bool EventIs(const Event &event, const char *kind, void *self, void *argument04 = nullptr, void *argument08 = nullptr,
             std::uint32_t deletingFlags = 0) {
    return event.kind == kind && event.self == self && event.argument04 == argument04 && event.argument08 == argument08 &&
           event.deletingFlags == deletingFlags;
}

void CheckInitialized(SubList &object, const char *what, int expectedField18 = static_cast<int>(kNegativeOne),
                      int expectedField1C = static_cast<int>(kNegativeOne), unsigned char expectedField3D = 0) {
    Check(*reinterpret_cast<void **>(&object) == kSubListVtable, what);
    Check(object.m_field18 == expectedField18, "SubList +0x18 has the setup-dependent expected value");
    Check(object.m_field1C == expectedField1C, "SubList +0x1C has the setup-dependent expected value");
    Check(object.m_field3D == expectedField3D, "SubList +0x3D has the setup-dependent expected value");
}

struct ReadEvent {
    void *destination;
    std::uintptr_t value;
    std::uint32_t size;
};

struct StreamTestDataPoint {
    std::uint32_t size;
    std::uintptr_t value;
};

std::vector<ReadEvent> readEvents;
std::vector<StreamTestDataPoint> readValues;
alignas(ListItem) unsigned char createdItemListStorage[sizeof(ListItem)] = {};
ListItem *createdItemList = reinterpret_cast<ListItem *>(createdItemListStorage);
int listLoaderCalls = 0;
int resolverCalls = 0;
void *resolverArgument = nullptr;
void *resolverContext = nullptr;
void *expectedSerializationContext = nullptr;
void *loadedList = nullptr;
void *resolvedPlayer = nullptr;

void ResetStreamFixture(std::initializer_list<StreamTestDataPoint> values) {
    events.clear();
    readEvents.clear();
    readValues.assign(values.begin(), values.end());
    listLoaderCalls = 0;
    resolverCalls = 0;
    resolverArgument = nullptr;
    resolverContext = nullptr;
}

struct StreamReferenceChain {
    void *padding0;
    void *worldAt8;
    void *playerSourceAtC;
};

struct EntityReferenceHolder {
    void *padding0;
    void *referencesAt4;
};

struct WorldAtFC {
    unsigned char padding[0xFC];
    void *playersAtFC;
};

} // namespace

extern "C" {

void *CallSubListCreateSubList_005FDBE0(SubList *self, void *argument) {
    Record("createSubList", self, argument);
    return createdItemList;
}

void CallSubListField10Method_005FDE90(SubList *self, void *argument04) {
    Record("field10", self, argument04);
}

void CallSubListField14Method_005FDF10(SubList *self, void *argument04) {
    Record("field14", self, argument04);
}

void CallSubListItemDeletingDestroy(void *item, std::uint32_t deletingFlags) {
    Record("itemDestroy", item, nullptr, nullptr, deletingFlags);
}

void FreeMemory_006137BE(void *pointer) {
    Record("free", pointer);
}

void ReadGuardedBytes_00542850(void *context, void *destination, std::uint32_t count) {
    Check(destination != nullptr, "0x005FDA30 passes a non-null guarded-read destination");
    Check(!readValues.empty(), "0x005FDA30 performs only the recorded guarded reads");

    const StreamTestDataPoint point = readValues.front();
    readValues.erase(readValues.begin());

    Check(point.size == count, "0x005FDA30 uses the expected guarded-read size");
    std::memset(destination, 0, count);

    if (count == 1) {
        *static_cast<unsigned char *>(destination) = static_cast<unsigned char>(point.value);
    } else if (count == 2) {
        *static_cast<std::uint16_t *>(destination) = static_cast<std::uint16_t>(point.value);
    } else if (count == 4) {
        *static_cast<std::uint32_t *>(destination) = static_cast<std::uint32_t>(point.value);
    }

    readEvents.push_back({destination, point.value, count});
    Check(context == expectedSerializationContext, "0x005FDA30 uses its second argument as the serialization context");
}

void LoadSubListItems_00601510(ListItem *list, void *context) {
    Check(list == createdItemList, "0x005FDA30 loads the collection returned by virtual slot 3");
    Check(context == expectedSerializationContext, "0x005FDA30 loads the collection with its serialization context");
    ++listLoaderCalls;
    loadedList = list;
}

void *ResolveEntityByIndex_004D13A0(void *context, std::uint16_t index) {
    ++resolverCalls;
    resolverContext = context;
    resolverArgument = reinterpret_cast<void *>(static_cast<std::uintptr_t>(index));
    return resolvedPlayer;
}

} // extern "C"

#define DEF_V10(base)                                                                                                                                \
    void *SubList::v##base##0() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##1() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##2() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##3() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##4() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##5() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##6() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##7() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##8() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }                                                                                                                                                \
    void *SubList::v##base##9() {                                                                                                                    \
        return 0;                                                                                                                                    \
    }

void *SubList::v0() {
    return 0;
}
void *SubList::v1() {
    return 0;
}
void *SubList::v2() {
    return 0;
}
void *SubList::v3(void *) {
    return 0;
    return &createdItemList;
}
void *SubList::v4() {
    return 0;
}
void *SubList::v5() {
    return 0;
}
void *SubList::v6() {
    return 0;
}
void *SubList::v7() {
    return 0;
}
void *SubList::v8() {
    return 0;
}
void *SubList::v9() {
    return 0;
}
void *SubList::v10() {
    return 0;
}
void *SubList::v11() {
    return 0;
}
void *SubList::v12() {
    return 0;
}
void *SubList::v13() {
    return 0;
}
void *SubList::v14() {
    return 0;
}
void *SubList::v15() {
    return 0;
}
void *SubList::v16() {
    return 0;
}
void *SubList::v17(void *, void *, void *) {
    return 0;
}
void *SubList::v18() {
    return 0;
}
void *SubList::v19() {
    return 0;
}
void *SubList::v20() {
    return 0;
}
void *SubList::v21(int) {
    return 0;
}
void *SubList::v22(void *) {
    return 0;
}
void *SubList::v23() {
    return 0;
}
void *SubList::v24(void *) {
    return 0;
}
void *SubList::v25() {
    return 0;
}
void *SubList::v26(void *) {
    return 0;
}
void *SubList::v27() {
    return 0;
}
void *SubList::v28() {
    return 0;
}
void *SubList::v29() {
    return 0;
}

DEF_V10(3)
void *SubList::v40() {
    return 0;
}
void *SubList::v41() {
    return 0;
}
void *SubList::v42(void *, float, float, float) {
    return 0;
}
void *SubList::v43() {
    return 0;
}
void *SubList::v44() {
    return 0;
}
void *SubList::v45() {
    return 0;
}
void *SubList::v46() {
    return 0;
}
void *SubList::v47() {
    return 0;
}
void *SubList::v48() {
    return 0;
}
void *SubList::v49() {
    return 0;
}
DEF_V10(5)
DEF_V10(6)
void *SubList::v70() {
    return 0;
}
float SubList::GetRange() {
    return 0.0f;
}
void *SubList::v72() {
    return 0;
}
void *SubList::v73() {
    return 0;
}
void *SubList::v74() {
    return 0;
}
void *SubList::v75() {
    return 0;
}
void *SubList::v76() {
    return 0;
}
void *SubList::v77() {
    return 0;
}
void *SubList::v78() {
    return 0;
}
void *SubList::v79() {
    return 0;
}
DEF_V10(8)
DEF_V10(9)
DEF_V10(10)
DEF_V10(11)
DEF_V10(12)
void *SubList::v130() {
    return 0;
}
void *SubList::v131() {
    return 0;
}
void *SubList::v132() {
    return 0;
}
void *SubList::v133() {
    return 0;
}
void *SubList::v134() {
    return 0;
}
void *SubList::v135() {
    return 0;
}
Vec3 SubList::v136() {
    Vec3 v;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    return v;
}
void *SubList::v137() {
    return 0;
}
void *SubList::v138() {
    return 0;
}
void *SubList::v139() {
    return 0;
}
DEF_V10(14)
DEF_V10(15)
DEF_V10(16)
DEF_V10(17)
DEF_V10(18)

void *SubList::v190(void *, int, int) {
    return 0;
}
void *SubList::v193(short) {
    return 0;
}
void *SubList::v194(void *) {
    return 0;
}
void *SubList::v195() {
    return 0;
}
void *SubList::v196(void *) {
    return 0;
}
void *SubList::v197() {
    return 0;
}
void *SubList::v198() {
    return 0;
}
void *SubList::v199(short, void *, float, float, float) {
    return 0;
}
void *SubList::v200() {
    return 0;
}
BaseList *SubList::v201() {
    return 0;
}

int VerifyStreamSetup() {
    StreamReferenceChain serializationContext{};
    StreamReferenceChain alternateSerializationContext{};
    WorldAtFC world{};
    int resolvedPlayerTarget = 0x777;
    resolvedPlayer = &resolvedPlayerTarget;
    void *playerArray[4] = {reinterpret_cast<void *>(0x100), reinterpret_cast<void *>(0x101), reinterpret_cast<void *>(0x102), &resolvedPlayerTarget};
    EntityReferenceHolder entityReferences = {nullptr, playerArray};
    world.playersAtFC = &entityReferences;
    serializationContext.worldAt8 = &world;

    SubList object{};
    Seed(object);
    *reinterpret_cast<void **>(&object) = kSubListVtable;
    ResetStreamFixture({
        {1, 0x5A},
        {4, 0x00000123},
        {4, 0x00000456},
        {4, 0x00000789},
        {4, 0x00000ABC},
        {4, 0x00000DEF},
        {4, 0x00001234},
        {4, 0x00001567},
        {4, 0x0000189A},
        {1, 1},
        {2, 3},
        {1, 2},
        {2, 4},
    });
    expectedSerializationContext = &serializationContext;

    Check(object.StreamSetup005FDA30(nullptr, &serializationContext) == 1, "0x005FDA30 returns one");

    Check(object.m_field4_short == 0, "0x005FDA30 clears +0x04");
    Check(object.m_field8 == reinterpret_cast<WorldContainer *>(&serializationContext), "0x005FDA30 stores its second argument at +0x08");
    Check(object.m_fieldC == 0x5A, "0x005FDA30 reads one byte into +0x0C");
    Check(object.m_field10 == 0x123, "0x005FDA30 reads +0x10");
    Check(object.m_field14 == 0x456, "0x005FDA30 reads +0x14");
    Check(object.m_field18 == 0x789, "0x005FDA30 reads +0x18");
    Check(object.m_field1C == 0xABC, "0x005FDA30 reads +0x1C");
    Check(object.m_field20 == 0xDEF, "0x005FDA30 reads +0x20");
    Check(object.m_field24 == 0x1234, "0x005FDA30 reads +0x24");
    Check(object.m_field28 == 0x1567, "0x005FDA30 reads +0x28");
    Check(object.m_field2C == 0x189A, "0x005FDA30 reads +0x2C");
    Check(object.m_field3D == 1, "0x005FDA30 reads or clears +0x3D according to the retail comparison");
    Check(object.m_field3C == 2, "0x005FDA30 reads +0x3C");
    Check(object.m_field34 == createdItemList, "0x005FDA30 stores virtual slot 3's result at +0x34");
    Check(object.m_field30 == &resolvedPlayerTarget,
          "0x005FDA30 resolves +0x30 through context +0x08, world +0xFC, holder +0x04, and the read index");
    Check(object.m_field38 == resolvedPlayer, "0x005FDA30 resolves +0x38 through 0x004D13A0");
    Check(listLoaderCalls == 1, "0x005FDA30 calls 0x00601510 once");
    Check(resolverCalls == 1, "0x005FDA30 calls 0x004D13A0 once");
    Check(resolverContext == &serializationContext, "0x005FDA30 passes its serialization context to 0x004D13A0");
    Check(resolverArgument == reinterpret_cast<void *>(4), "0x005FDA30 passes the final two-byte stream value to 0x004D13A0");
    Check(loadedList == createdItemList, "0x005FDA30 loads the collection at +0x34");
    Check(readEvents.size() == 13, "0x005FDA30 performs thirteen guarded reads");
    Check(readEvents[0].destination == &object.m_fieldC && readEvents[0].size == 1, "0x005FDA30 first reads one byte into +0x0C");
    Check(readEvents[3].destination == &object.m_field18 && readEvents[3].size == 4, "0x005FDA30 later reads four bytes into +0x18");
    Check(readEvents[12].size == 2, "0x005FDA30 reads two bytes before resolving +0x38");
    Check(events.size() == 1 && events[0].kind == "createSubList" && events[0].self == &object && events[0].argument04 == &serializationContext,
          "0x005FDA30 creates the +0x34 collection through virtual slot 3 with the context");

    ResetStreamFixture({
        {1, 0x5A},
        {4, 0xFFFFFFFFu},
        {4, 0xFFFFFFFFu},
        {4, 0x00000789},
        {4, 0x00000ABC},
        {4, 0x00000DEF},
        {4, 0x00001234},
        {4, 0x00001567},
        {4, 0x0000189A},
        {1, 1},
        {2, 3},
        {1, 2},
        {2, 4},
    });
    Seed(object);
    *reinterpret_cast<void **>(&object) = kSubListVtable;
    Check(object.StreamSetup005FDA30(nullptr, &serializationContext) == 1, "0x005FDA30 returns one on the sentinel path");
    Check(object.m_field10 == 0, "0x005FDA30 converts the -1 +0x10 stream value to zero");
    Check(object.m_field14 == 0, "0x005FDA30 converts the -1 +0x14 stream value to zero");
    return 0;
}

int VerifyPlayerSetup() {
    SubList object{};
    int contextValue = 0x321;
    void *context = &contextValue;
    Seed(object);
    object.m_field18 = 0x777;
    object.m_field1C = 0x888;
    *reinterpret_cast<void **>(&object) = kSubListVtable;
    events.clear();

    Check(object.PlayerSetup005FDB90(context) == 1, "0x005FDB90 returns one");
    Check(object.m_field4_short == 0, "0x005FDB90 clears +0x04");
    Check(object.m_field8 == context, "0x005FDB90 stores its argument at +0x08");
    Check(object.m_fieldC == 0, "0x005FDB90 clears +0x0C");
    Check(object.m_field10 == 0, "0x005FDB90 clears +0x10");
    Check(object.m_field14 == 0, "0x005FDB90 clears +0x14");
    Check(object.m_field18 == 0x777, "0x005FDB90 preserves +0x18");
    Check(object.m_field1C == 0x888, "0x005FDB90 preserves +0x1C");
    Check(object.m_field20 == 0 && object.m_field24 == 0 && object.m_field28 == 0 && object.m_field2C == 0 && object.m_field30 == nullptr,
          "0x005FDB90 clears +0x20 through +0x30");
    Check(object.m_field34 == createdItemList, "0x005FDB90 stores virtual slot 3's result at +0x34");
    Check(object.m_field38 == nullptr, "0x005FDB90 clears +0x38");
    Check(object.m_field3C == 0, "0x005FDB90 clears +0x3C");
    Check(object.m_field3D == 0, "0x005FDB90 clears +0x3D");
    Check(events.size() == 1 && events[0].kind == "createSubList" && events[0].self == &object && events[0].argument04 == context,
          "0x005FDB90 creates the +0x34 collection through virtual slot 3 with its argument");
    return 0;
}
int main() {
    static_assert(offsetof(SubList, m_field18) == 0x18);
    static_assert(offsetof(SubList, m_field1C) == 0x1C);
    static_assert(offsetof(SubList, m_field34) == 0x34);
    static_assert(offsetof(SubList, m_field3D) == 0x3D);

    int streamSetupResult = VerifyStreamSetup();
    if (streamSetupResult != 0) {
        return streamSetupResult;
    }
    events.clear();
    readEvents.clear();
    readValues.clear();
    int playerSetupResult = VerifyPlayerSetup();
    if (playerSetupResult != 0) {
        return playerSetupResult;
    }

    events.clear();
    readEvents.clear();
    readValues.clear();

    int ignoredFirstArgument = 0x11;
    void *ignoredFirst = &ignoredFirstArgument;
    StreamReferenceChain constructorContext{};
    void *serializationContext = &constructorContext;
    WorldAtFC constructorWorld{};
    int constructorResolvedTarget = 0x333;
    void *constructorReferences[4] = {reinterpret_cast<void *>(0x100), reinterpret_cast<void *>(0x101), reinterpret_cast<void *>(0x102),
                                      &constructorResolvedTarget};
    EntityReferenceHolder constructorReferenceHolder = {nullptr, constructorReferences};
    constructorWorld.playersAtFC = &constructorReferenceHolder;
    constructorContext.worldAt8 = &constructorWorld;
    resolvedPlayer = &constructorResolvedTarget;

    SubList object{};
    Seed(object);
    ResetStreamFixture({
        {1, 0x5A},
        {4, 0x00000123},
        {4, 0x00000456},
        {4, 0x00000789},
        {4, 0x00000ABC},
        {4, 0x00000DEF},
        {4, 0x00001234},
        {4, 0x00001567},
        {4, 0x0000189A},
        {1, 1},
        {2, 3},
        {1, 2},
        {2, 4},
    });
    expectedSerializationContext = serializationContext;
    Check(object.Construct005FD970(ignoredFirst, serializationContext, 1) == &object, "0x005FD970 returns the SubList object");
    CheckInitialized(object, "0x005FD970 installs the SubList vtable", 0x789, 0xABC, 1);
    Check(events.size() == 1 && events[0].kind == "createSubList" && events[0].self == &object && events[0].argument04 == serializationContext,
          "0x005FD970 calls 0x005FDA30, whose virtual slot 3 receives the serialization context");

    Seed(object);
    Check(object.Construct005FD970(ignoredFirst, serializationContext, 0) == &object, "0x005FD970 returns the SubList object without setup");
    CheckInitialized(object, "0x005FD970 still installs the SubList vtable");
    Check(events.size() == 1, "0x005FD970 skips 0x005FDA30 when its third argument is zero");

    Seed(object);
    Check(object.Construct005FD9D0(serializationContext, 1) == &object, "0x005FD9D0 returns the SubList object");
    CheckInitialized(object, "0x005FD9D0 installs the SubList vtable and preserves the sentinels");
    Check(events.size() == 2 && events[1].kind == "createSubList" && events[1].self == &object && events[1].argument04 == serializationContext,
          "0x005FD9D0 calls 0x005FDB90, whose virtual slot 3 receives its first argument");

    Seed(object);
    Check(object.Construct005FD9D0(serializationContext, 0) == &object, "0x005FD9D0 returns the SubList object without setup");
    CheckInitialized(object, "0x005FD9D0 still installs the SubList vtable");
    Check(events.size() == 2, "0x005FD9D0 skips 0x005FDB90 when its second argument is zero");
    events.clear();
    int itemStorage = 0;
    void *item = &itemStorage;
    Seed(object);
    object.m_field34 = static_cast<ListItem *>(item);
    object.Teardown005FDA00();
    Check(*reinterpret_cast<void **>(&object) == kSubListVtable, "0x005FDA00 installs the SubList vtable");
    Check(object.m_field34 == nullptr, "0x005FDA00 clears the field at +0x34");
    Check(events.size() == 3, "0x005FDA00 tears down without freeing");
    Check(EventIs(events[0], "field10", &object, nullptr) && EventIs(events[1], "field14", &object, nullptr) &&
              EventIs(events[2], "itemDestroy", item, nullptr, nullptr, 1),
          "0x005FDA00 calls both +0x10 and +0x14 methods before destroying +0x34 with flags one");

    events.clear();
    Seed(object);
    object.m_field34 = static_cast<ListItem *>(item);
    Check(object.DeletingDestroy005FD9B0(0) == &object, "0x005FD9B0 returns the SubList object");
    Check(*reinterpret_cast<void **>(&object) == kSubListVtable, "0x005FD9B0 restores the SubList vtable");
    Check(object.m_field34 == nullptr, "0x005FD9B0 clears the field at +0x34");
    Check(events.size() == 3, "0x005FD9B0 tears down without freeing when bit zero is clear");
    Check(EventIs(events[0], "field10", &object, nullptr) && EventIs(events[1], "field14", &object, nullptr) &&
              EventIs(events[2], "itemDestroy", item, nullptr, nullptr, 1),
          "0x005FD9B0 calls both +0x10 and +0x14 methods before destroying +0x34 with flags one");

    events.clear();
    Seed(object);
    object.m_field34 = nullptr;
    Check(object.DeletingDestroy005FD9B0(1) == &object, "0x005FD9B0 returns the SubList object with flags one");
    Check(events.size() == 3, "0x005FD9B0 does not destroy a null +0x34 field");
    Check(EventIs(events[0], "field10", &object, nullptr) && EventIs(events[1], "field14", &object, nullptr) && EventIs(events[2], "free", &object),
          "0x005FD9B0 frees the object after teardown when bit zero is set");

    events.clear();
    Seed(object);
    object.m_field34 = nullptr;
    Check(object.DeletingDestroy005FD9B0(2) == &object, "0x005FD9B0 returns the SubList object with flags two");
    Check(events.size() == 2, "0x005FD9B0 performs teardown for flags two");
    Check(EventIs(events[0], "field10", &object, nullptr) && EventIs(events[1], "field14", &object, nullptr),
          "0x005FD9B0 does not free when only a bit above bit zero is set");

    std::cout << "PASS: SubList lifecycle at 0x005FD970 through 0x005FDBDF\n";
    return 0;
}
