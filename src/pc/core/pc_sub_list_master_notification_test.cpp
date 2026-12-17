// Native behavior coverage for 0x005FDF90, the PC counterpart of
// SubList::func_0013C0D0.

#include "sub_list.h"

#include <algorithm>
#include <cstddef>

#include "pc_sub_list_test_virtuals.h"
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kFill = 0xA5;

struct Event {
    std::string kind;
    void *argument04;
    void *argument08;
    void *argument00C;
    std::int32_t integer;
};

std::vector<Event> events;

void Record(const std::string &kind, void *argument04 = nullptr, void *argument08 = nullptr, void *argument00C = nullptr, std::int32_t integer = 0) {
    events.push_back({kind, argument04, argument08, argument00C, integer});
}

bool EventIs(const Event &event, const char *kind, void *argument04 = nullptr, void *argument08 = nullptr, void *argument00C = nullptr,
             std::int32_t integer = 0) {
    return event.kind == kind && event.argument04 == argument04 && event.argument08 == argument08 && event.argument00C == argument00C &&
           event.integer == integer;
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

void SeedRecords(PCSubListMasterRecord records[], std::size_t count) {
    std::fill(reinterpret_cast<std::uint8_t *>(records), reinterpret_cast<std::uint8_t *>(records + count), kFill);
}

std::int32_t PointerInteger(void *pointer) {
    return static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(pointer));
}

} // namespace

extern "C" {

void CallSubListEventMethod44_005FDF90(SubList *self, void *world, void *currentMaster, void *masterRecord) {
    Record("subListEvent", self, world, currentMaster, static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(masterRecord)));
}

void CallSubListCollectionEventMethod1C_005FDF90(void *list, void *world, void *currentMaster, void *masterRecord) {
    Record("collectionEvent", list, world, currentMaster, static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(masterRecord)));
}

void CallPlayerNotificationMethod4C_005FDF90(void *player, std::int32_t notification) {
    Record("playerNotification", player, nullptr, nullptr, notification);
}

} // extern "C"

void ListItem::v0() {}
void ListItem::v1() {}
void ListItem::v2() {}
void ListItem::v3() {}
int ListItem::Action() {
    return 0;
}
void ListItem::Save(void *) {}
int ListItem::v8() {
    return 0;
}
void ListItem::Method9(void *, void *, void *) {}
bool ListItem::Method10() {
    return false;
}
void ListItem::Method11() {}
bool ListItem::Method12() {
    return false;
}
int ListItem::Method13() {
    return 0;
}
int ListItem::Method14() {
    return 0;
}
int ListItem::Method15(void *, float, float, float) {
    return 0;
}
void ListItem::v16() {}
void ListItem::v17() {}
void ListItem::Method18(int) {}
void ListItem::Method19(int, int, int) {}
void ListItem::v20() {}
void *ListItem::v21() {
    return nullptr;
}
void ListItem::v22() {}
void ListItem::v23() {}
void ListItem::v24() {}
void ListItem::v25() {}
void ListItem::Method26() {}

#define DEFINE_PLAYER_CONTEXT_BLOCK(base)                                                                                                            \
    void *PlayerContext::v##base##0() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##1() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##2() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##3() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##4() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##5() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##6() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##7() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##8() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    void *PlayerContext::v##base##9() {                                                                                                              \
        return nullptr;                                                                                                                              \
    }

DEFINE_PLAYER_CONTEXT_BLOCK(0)
void *PlayerContext::v10() {
    return nullptr;
}
void *PlayerContext::v11() {
    return nullptr;
}
void *PlayerContext::v12() {
    return nullptr;
}
void *PlayerContext::v13() {
    return nullptr;
}
void *PlayerContext::v14() {
    return nullptr;
}
void *PlayerContext::v15() {
    return nullptr;
}
void *PlayerContext::v16() {
    return nullptr;
}
void *PlayerContext::Method17(int) {
    return nullptr;
}

int main() {
    static_assert(offsetof(PCSubListMasterObjects, recordsAt04) == 0x04);
    static_assert(offsetof(PCSubListMasterObjects, countAt08) == 0x08);
    static_assert(offsetof(PCSubListMasterRecord, identifierAt06) == 0x06);
    static_assert(offsetof(PCSubListMasterRecord, candidateAt34) == 0x34);
    static_assert(offsetof(PCSubListMasterRecord, candidateAt38) == 0x38);
    static_assert(offsetof(PCSubListMasterRecord, candidateAt3C) == 0x3C);
    static_assert(offsetof(PCSubListMasterRecord, candidateAt40) == 0x40);
    static_assert(offsetof(PCSubListMasterWorld, masterObjectsAtFC) == 0xFC);
    static_assert(offsetof(PCSubListPlayer, targetTypeAt10) == 0x10);
    static_assert(offsetof(SubList, m_field30) == 0x30);
    static_assert(offsetof(SubList, m_field34) == 0x34);

    SubList object;
    PlayerContext player;
    PCSubListMasterWorld world;
    PCSubListMasterObjects objects;
    PCSubListMasterRecord records[3];
    PCSubListMasterRecord *recordPointers[3];
    unsigned char currentMasterStorage[8];
    ListItem collection;

    Seed(object);
    std::fill(reinterpret_cast<std::uint8_t *>(&player), reinterpret_cast<std::uint8_t *>(&player) + sizeof(player), kFill);
    std::fill(reinterpret_cast<std::uint8_t *>(&world), reinterpret_cast<std::uint8_t *>(&world) + sizeof(world), kFill);
    std::fill(reinterpret_cast<std::uint8_t *>(&objects), reinterpret_cast<std::uint8_t *>(&objects) + sizeof(objects), kFill);
    SeedRecords(records, 3);
    std::fill(currentMasterStorage, currentMasterStorage + sizeof(currentMasterStorage), kFill);

    world.masterObjectsAtFC = &objects;
    recordPointers[0] = &records[0];
    recordPointers[1] = &records[1];
    recordPointers[2] = &records[2];
    objects.recordsAt04 = recordPointers;
    objects.countAt08 = 3;
    records[0].identifierAt06 = 10;
    records[1].identifierAt06 = 20;
    records[2].identifierAt06 = 30;
    *reinterpret_cast<std::uint16_t *>(currentMasterStorage + 0x06) = 20;
    object.m_field8 = reinterpret_cast<WorldContainer *>(&player);
    object.m_field34 = &collection;

    object.m_field30 = nullptr;
    events.clear();
    object.UpdateMaster_005FDF90(&world);
    Check(events.size() == 2, "0x005FDF90 uses the null-current fallback with exactly two event calls");
    Check(EventIs(events[0], "subListEvent", &object, &world, nullptr) && EventIs(events[1], "collectionEvent", &collection, &world, nullptr),
          "0x005FDF90 sends null current and record values to both fallback events");
    Check(object.m_field30 == nullptr, "0x005FDF90 leaves +0x30 null on the fallback path");

    world.masterObjectsAtFC = nullptr;
    object.m_field30 = currentMasterStorage;
    events.clear();
    object.UpdateMaster_005FDF90(&world);
    Check(events.size() == 2, "0x005FDF90 uses the null-object-header fallback with exactly two event calls");
    Check(EventIs(events[0], "subListEvent", &object, &world, nullptr) && EventIs(events[1], "collectionEvent", &collection, &world, nullptr),
          "0x005FDF90 sends null values when the header at world +0xFC is null");
    Check(object.m_field30 == currentMasterStorage, "0x005FDF90 leaves +0x30 unchanged when the object header is null");

    world.masterObjectsAtFC = &objects;
    *reinterpret_cast<std::uint16_t *>(currentMasterStorage + 0x06) = 99;
    object.m_field30 = currentMasterStorage;
    events.clear();
    object.UpdateMaster_005FDF90(&world);
    Check(events.empty(), "0x005FDF90 makes no event calls when no master record matches");
    Check(object.m_field30 == currentMasterStorage, "0x005FDF90 leaves +0x30 unchanged when no record matches");

    *reinterpret_cast<std::uint16_t *>(currentMasterStorage + 0x06) = 20;
    for (int candidateIndex = 0; candidateIndex < 4; ++candidateIndex) {
        SeedRecords(records, 3);
        records[0].identifierAt06 = 10;
        records[1].identifierAt06 = 20;
        records[2].identifierAt06 = 30;
        std::int32_t *candidates = &records[1].candidateAt34;
        candidates[0] = 0;
        candidates[1] = 0;
        candidates[2] = 0;
        candidates[3] = 0;
        candidates[candidateIndex] = 0x210 + candidateIndex;
        player.m_target_type = 0x210 + candidateIndex;

        object.m_field8 = reinterpret_cast<WorldContainer *>(&player);
        object.m_field30 = currentMasterStorage;
        object.m_field34 = &collection;
        events.clear();
        object.UpdateMaster_005FDF90(&world);

        Check(events.size() == 3, "0x005FDF90 sends three events for a matching master record");
        Check(EventIs(events[0], "playerNotification", &player, nullptr, nullptr, 0x210 + candidateIndex),
              "0x005FDF90 notifies the player through virtual slot +0x4C");
        Check(EventIs(events[1], "subListEvent", &object, &world, currentMasterStorage, PointerInteger(&records[1])),
              "0x005FDF90 dispatches this through virtual slot +0x44 with world, current, and record");
        Check(EventIs(events[2], "collectionEvent", &collection, &world, currentMasterStorage, PointerInteger(&records[1])),
              "0x005FDF90 dispatches the collection through virtual slot +0x1C with world, current, and record");
        Check(object.m_field30 == &records[1], "0x005FDF90 replaces +0x30 with the matched record");
    }

    SeedRecords(records, 3);
    records[0].identifierAt06 = 10;
    records[1].identifierAt06 = 20;
    records[2].identifierAt06 = 30;
    records[1].candidateAt34 = 0x111;
    records[1].candidateAt38 = 0x222;
    records[1].candidateAt3C = 0x333;
    records[1].candidateAt40 = 0x444;
    player.m_target_type = 0x999;

    object.m_field30 = currentMasterStorage;
    object.m_field8 = reinterpret_cast<WorldContainer *>(&player);
    object.m_field34 = &collection;
    events.clear();
    object.UpdateMaster_005FDF90(&world);
    Check(events.size() == 3, "0x005FDF90 retains the fourth candidate and sends all three events");
    Check(EventIs(events[0], "playerNotification", &player, nullptr, nullptr, 0x444),
          "0x005FDF90 retains the non-zero fourth candidate after no player type matches");
    Check(EventIs(events[1], "subListEvent", &object, &world, currentMasterStorage, PointerInteger(&records[1])) &&
              EventIs(events[2], "collectionEvent", &collection, &world, currentMasterStorage, PointerInteger(&records[1])),
          "0x005FDF90 still dispatches this and collection events when no player type matches");
    Check(object.m_field30 == &records[1], "0x005FDF90 updates +0x30 when the retained fourth candidate is non-zero");

    records[1].candidateAt34 = 0x111;
    records[1].candidateAt38 = 0x222;
    records[1].candidateAt3C = 0x333;
    records[1].candidateAt40 = 0;
    object.m_field30 = currentMasterStorage;
    events.clear();
    object.UpdateMaster_005FDF90(&world);
    Check(events.size() == 2, "0x005FDF90 suppresses the player event when all candidates mismatch and +0x40 is zero");
    Check(EventIs(events[0], "subListEvent", &object, &world, currentMasterStorage, PointerInteger(&records[1])) &&
              EventIs(events[1], "collectionEvent", &collection, &world, currentMasterStorage, PointerInteger(&records[1])),
          "0x005FDF90 still sends this and collection events when the player event is suppressed");
    Check(object.m_field30 == &records[1], "0x005FDF90 still replaces +0x30 when the player event is suppressed");

    objects.countAt08 = 0;
    object.m_field30 = currentMasterStorage;
    events.clear();
    object.UpdateMaster_005FDF90(&world);
    Check(events.empty(), "0x005FDF90 treats a zero signed count as no matching record");

    objects.countAt08 = -1;
    events.clear();
    object.UpdateMaster_005FDF90(&world);
    Check(events.empty(), "0x005FDF90 treats a negative signed count as no matching record");

    std::cout << "PASS: SubList master notification at 0x005FDF90 through 0x005FE06F\n";
    return 0;
}