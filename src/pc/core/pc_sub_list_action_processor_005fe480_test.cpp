// Native behavior coverage for the validation-and-execution method at 0x005FE480.

#include "sub_list.h"

#include "pc_sub_list_test_virtuals.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iostream>
#include <utility>
#include <vector>

namespace {

enum class EventKind : std::uint8_t {
    CollectionEvaluate,
    ContextSlot170,
    ResolvePoint,
    PrimaryPositionQuery,
    VirtualSlot60,
    SecondaryPositionTest,
    FloatToInt,
    TerrainType,
    ResolverSlot124,
    SetAction,
};

struct CollectionEvaluateEvent {
    ListItem *list;
    std::uint8_t fieldCAtCall;
};

struct ContextSlot170Event {
    PCSubListStreamContext *object;
    std::uint32_t field04First;
    std::uint32_t field04Second;
    std::uint32_t eventCode;
    std::uint32_t category;
    std::uint32_t argument5;
    std::uint32_t argument6;
    std::uint8_t fieldCAtCall;
};

struct ResolvePointEvent {
    SubList *self;
    std::uint8_t fieldCAtCall;
};

struct PrimaryPositionQueryEvent {
    PCSubListStreamContext *object;
    std::int32_t point;
    std::uint32_t mask;
    std::uint8_t fieldCAtCall;
};

struct VirtualSlot60Event {
    SubList *self;
    std::uint32_t result;
};

struct SecondaryPositionTestEvent {
    PCSubListStreamContext *object;
    std::int32_t point;
    std::uint8_t fieldCAtCall;
};

struct FloatToIntEvent {
    float value;
};

struct TerrainTypeEvent {
    void *terrain;
    std::int32_t x;
    std::int32_t y;
    std::uint8_t fieldCAtCall;
};

struct ResolverSlot124Event {
    PCSubListResolverSource *object;
    std::uint32_t field04First;
    std::uint32_t field04Second;
    std::uint32_t eventCode;
    std::uint32_t category;
    std::uint32_t argument5;
    std::uint32_t argument6;
    std::uint8_t fieldCAtCall;
};

struct SetActionEvent {
    SubList *self;
    std::uint8_t action;
    std::uint8_t fieldCAtCall;
};

constexpr std::uint8_t kFill = 0xA5;
constexpr std::uint32_t kField04 = 0x12345678;
constexpr std::uint32_t kMask = 0x40000000;
constexpr std::uint32_t kCategory = 0x266;
constexpr std::uint32_t kResolverEvent206 = 0x206;
constexpr std::uint32_t kResolverEvent207 = 0x207;
constexpr std::uint32_t kContextEvent1F9 = 0x1F9;
constexpr std::int32_t kPrimaryPoint = 17;
constexpr std::int32_t kSecondaryPoint = 29;
constexpr std::int32_t kConvertedX = 31;
constexpr std::int32_t kConvertedY = -42;
constexpr float kField20Float = 3.75f;
constexpr float kField24Float = -2.5f;

std::vector<EventKind> events;
std::vector<CollectionEvaluateEvent> collectionEvents;
std::vector<ContextSlot170Event> context170Events;
std::vector<ResolvePointEvent> resolvePointEvents;
std::vector<PrimaryPositionQueryEvent> primaryQueryEvents;
std::vector<VirtualSlot60Event> slot60Events;
std::vector<SecondaryPositionTestEvent> secondaryTestEvents;
std::vector<FloatToIntEvent> floatToIntEvents;
std::vector<TerrainTypeEvent> terrainEvents;
std::vector<ResolverSlot124Event> resolverEvents;
std::vector<SetActionEvent> setActionEvents;

std::vector<std::uint8_t> collectionResults;
std::vector<std::int32_t> resolvePointResults;
std::vector<std::uint32_t> primaryQueryResults;
std::vector<std::uint32_t> slot60Results;
std::vector<bool> secondaryTestResults;
std::vector<std::int32_t> floatToIntResults;
std::vector<std::uint8_t> terrainResults;
bool slot60ClearsCounter = false;

SubList *activeObject = nullptr;
PCSubListStreamContext *activeContext = nullptr;
PCSubListResolverSource *activeResolverSource = nullptr;
PCSubListTerrainSource *activeTerrainSource = nullptr;
PCSubListCounter *activeCounter = nullptr;
alignas(void *) unsigned char activeListStorage[0x20] = {};

void Record(EventKind event) {
    events.push_back(event);
}

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        std::exit(2);
    }
}

void Seed(SubList &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kFill);
}

template <typename Result> Result TakeNext(std::vector<Result> &results, const char *what, Result fallback) {
    if (results.empty()) {
        return fallback;
    }

    const Result result = results.front();
    results.erase(results.begin());
    return result;
}

void ResetHarness(SubList &object, PCSubListStreamContext &context) {
    Seed(object);
    events.clear();
    collectionEvents.clear();
    context170Events.clear();
    resolvePointEvents.clear();
    primaryQueryEvents.clear();
    slot60Events.clear();
    secondaryTestEvents.clear();
    floatToIntEvents.clear();
    terrainEvents.clear();
    resolverEvents.clear();
    setActionEvents.clear();

    collectionResults.clear();
    resolvePointResults.clear();
    primaryQueryResults.clear();
    slot60Results.clear();
    secondaryTestResults.clear();
    floatToIntResults.clear();
    terrainResults.clear();
    slot60ClearsCounter = false;

    activeObject = &object;
    activeContext = &context;
    context.field24 = activeCounter;
}

void CheckSequence(std::initializer_list<EventKind> expected, const char *what) {
    const std::vector<EventKind> expectedSequence(expected);
    if (events != expectedSequence) {
        std::cerr << "SEQUENCE mismatch";
        for (const EventKind event : events) {
            std::cerr << ' ' << static_cast<int>(event);
        }
        std::cerr << "\nEXPECTED";
        for (const EventKind event : expectedSequence) {
            std::cerr << ' ' << static_cast<int>(event);
        }
        std::cerr << '\n';
    }
    Check(events == expectedSequence, what);
}

void CheckEmpty(const char *what) {
    Check(events.empty(), what);
    Check(collectionEvents.empty(), what);
    Check(context170Events.empty(), what);
    Check(resolvePointEvents.empty(), what);
    Check(primaryQueryEvents.empty(), what);
    Check(slot60Events.empty(), what);
    Check(secondaryTestEvents.empty(), what);
    Check(floatToIntEvents.empty(), what);
    Check(terrainEvents.empty(), what);
    Check(resolverEvents.empty(), what);
    Check(setActionEvents.empty(), what);
}

void PrepareObject(SubList &object, PCSubListStreamContext &context, std::uint8_t action) {
    ResetHarness(object, context);
    object.m_fieldC = action;
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field20_float = kField20Float;
    object.m_field24_float = kField24Float;
    object.m_field34 = reinterpret_cast<ListItem *>(activeListStorage);
}

void CheckSetAction(size_t index, std::uint8_t action, std::uint8_t fieldCAtCall, const char *what) {
    Check(setActionEvents.size() > index, what);
    Check(setActionEvents[index].self == activeObject && setActionEvents[index].action == action &&
              setActionEvents[index].fieldCAtCall == fieldCAtCall,
          what);
}

void CheckResolverEvent(size_t index, std::uint32_t eventCode, const char *what) {
    Check(resolverEvents.size() > index, what);
    const ResolverSlot124Event &event = resolverEvents[index];
    Check(event.object == activeResolverSource, what);
    Check(event.field04First == kField04 && event.field04Second == kField04, what);
    Check(event.eventCode == eventCode && event.category == kCategory, what);
    Check(event.argument5 == 0 && event.argument6 == 0, what);
    Check(event.fieldCAtCall == activeObject->m_fieldC, what);
}

void CheckTerrainIteration(size_t floatIndex, size_t terrainIndex, const char *what) {
    Check(floatToIntEvents.size() >= floatIndex + 2, "0x005FE480 has two float conversions for each terrain trial");
    Check(terrainEvents.size() >= terrainIndex + 1, "0x005FE480 has one terrain lookup for each terrain trial");
    Check(floatToIntEvents[floatIndex].value == kField24Float, "0x005FE480 converts Y first through 0x006139E4");
    Check(floatToIntEvents[floatIndex + 1].value == kField20Float, "0x005FE480 converts X second through 0x006139E4");
    Check(terrainEvents[terrainIndex].terrain == activeTerrainSource->terrainAt34, "0x005FE480 passes the +0x34 terrain source");
    Check(terrainEvents[terrainIndex].x == kConvertedX && terrainEvents[terrainIndex].y == kConvertedY,
          "0x005FE480 passes converted X and then converted Y to 0x00584E00");
    Check(terrainEvents[terrainIndex].fieldCAtCall == activeObject->m_fieldC, "0x005FE480 performs terrain lookup while action 6 is still stored");
}

} // namespace

extern "C" {

std::uint8_t CallSubListCollectionEvaluate_00601BD0(ListItem *list) {
    Record(EventKind::CollectionEvaluate);
    const std::uint8_t result = TakeNext(collectionResults, "unused collection result", std::uint8_t{0});
    collectionEvents.push_back({list, activeObject->m_fieldC});
    return result;
}

void CallSubListContextObjectSlot170(PCSubListStreamContext *object, std::uint32_t field04First, std::uint32_t field04Second, std::uint32_t eventCode,
                                     std::uint32_t category, std::uint32_t argument5, std::uint32_t argument6) {
    Record(EventKind::ContextSlot170);
    context170Events.push_back({object, field04First, field04Second, eventCode, category, argument5, argument6, activeObject->m_fieldC});
}

std::int32_t CallSubListResolvePoint_005FE910(SubList *self) {
    Record(EventKind::ResolvePoint);
    const std::int32_t result = TakeNext(resolvePointResults, "unused resolve result", std::int32_t{0});
    resolvePointEvents.push_back({self, activeObject->m_fieldC});
    return result;
}

std::uint32_t CallSubListPrimaryPositionQuery_004D3740(PCSubListStreamContext *object, std::int32_t point, std::uint32_t mask) {
    Record(EventKind::PrimaryPositionQuery);
    const std::uint32_t result = TakeNext(primaryQueryResults, "unused primary query result", std::uint32_t{0});
    primaryQueryEvents.push_back({object, point, mask, activeObject->m_fieldC});
    return result;
}

std::uint32_t CallSubListVirtualSlot60(SubList *self) {
    Record(EventKind::VirtualSlot60);
    const std::uint32_t result = TakeNext(slot60Results, "unused slot +0x60 result", std::uint32_t{0});
    slot60Events.push_back({self, result});
    if (slot60ClearsCounter) {
        activeContext->field24 = nullptr;
    }
    return result;
}

bool CallSubListSecondaryPositionTest_004D3070(PCSubListStreamContext *object, std::int32_t point) {
    Record(EventKind::SecondaryPositionTest);
    const bool result = TakeNext(secondaryTestResults, "unused secondary test result", false);
    secondaryTestEvents.push_back({object, point, activeObject->m_fieldC});
    return result;
}

std::int32_t CallSubListFloatToInt_006139E4(float value) {
    Record(EventKind::FloatToInt);
    const std::int32_t result = TakeNext(floatToIntResults, "unused float result", std::int32_t{0});
    floatToIntEvents.push_back({value});
    return result;
}

std::uint8_t CallSubListTerrainType_00584E00(void *terrain, std::int32_t x, std::int32_t y) {
    Record(EventKind::TerrainType);
    const std::uint8_t result = TakeNext(terrainResults, "unused terrain result", std::uint8_t{0});
    terrainEvents.push_back({terrain, x, y, activeObject->m_fieldC});
    return result;
}

void CallSubListResolverSlot124(PCSubListResolverSource *object, std::uint32_t field04First, std::uint32_t field04Second, std::uint32_t eventCode,
                                std::uint32_t category, std::uint32_t argument5, std::uint32_t argument6) {
    Record(EventKind::ResolverSlot124);
    resolverEvents.push_back({object, field04First, field04Second, eventCode, category, argument5, argument6, activeObject->m_fieldC});
}

void CallSubListSetAction_005FE2D0(SubList *self, std::int32_t action) {
    Record(EventKind::SetAction);
    setActionEvents.push_back({self, static_cast<std::uint8_t>(action), self->m_fieldC});
}

} // extern "C"

int main() {
    static_assert(offsetof(PCSubListStreamContext, vtablePointerAt00) == 0x00);
    static_assert(offsetof(PCSubListStreamContext, field04) == 0x04);
    static_assert(offsetof(PCSubListStreamContext, worldAt08) == 0x08);
    static_assert(offsetof(PCSubListStreamContext, entitySourceAt0C) == 0x0C);
    static_assert(offsetof(PCSubListStreamContext, field24) == 0x24);
    static_assert(offsetof(PCSubListStreamContext, field38Bits) == 0x38);
    static_assert(offsetof(PCSubListStreamContext, field38Float) == 0x38);
    static_assert(offsetof(PCSubListStreamContext, field3CBits) == 0x3C);
    static_assert(offsetof(PCSubListStreamContext, field3CFloat) == 0x3C);
    static_assert(offsetof(PCSubListResolverSource, vtablePointerAt00) == 0x00);
    static_assert(offsetof(PCSubListResolverSource, lookupContextAt8C) == 0x8C);
    static_assert(offsetof(PCSubListTerrainSource, terrainAt34) == 0x34);
    static_assert(offsetof(PCSubListCounter, countAt04) == 0x04);
    static_assert(offsetof(SubList, m_fieldC) == 0x0C);
    static_assert(offsetof(SubList, m_field20) == 0x20);
    static_assert(offsetof(SubList, m_field24) == 0x24);
    static_assert(offsetof(SubList, m_field34) == 0x34);

    SubList object;
    PCSubListStreamContext context;
    PCSubListResolverSource resolverSource;
    PCSubListTerrainSource terrainSource;
    PCSubListCounter counter;
    int terrainObjectValue = 0x55667788;
    void *terrainObject = &terrainObjectValue;
    alignas(void *) unsigned char listStorage[0x20]{};

    context.vtablePointerAt00 = reinterpret_cast<void *>(0xAAAAAAAA);
    context.field04 = kField04;
    context.worldAt08 = reinterpret_cast<void *>(0xBBBBBBBB);
    context.entitySourceAt0C = &resolverSource;
    context.field38Float = 8.5f;
    context.field3CFloat = -9.5f;
    resolverSource.vtablePointerAt00 = reinterpret_cast<void *>(0xCCCCCCCC);
    resolverSource.lookupContextAt8C = &terrainSource;
    terrainSource.terrainAt34 = terrainObject;
    counter.countAt04 = 1;
    activeResolverSource = &resolverSource;
    activeTerrainSource = &terrainSource;
    activeCounter = &counter;
    activeContext = &context;

    const std::uint8_t zeroReturnActions[] = {0, 2, 3, 5, 7, 8, 9, 10, 12, 14, 255};
    for (const std::uint8_t action : zeroReturnActions) {
        PrepareObject(object, context, action);
        Check(object.ValidateAndExecute_005FE480() == 0, "0x005FE480 returns zero for an unmapped action");
        CheckEmpty("0x005FE480 makes no native calls for an unmapped action");
    }

    PrepareObject(object, context, 1);
    Check(object.ValidateAndExecute_005FE480() == 1, "Done at action 1 returns one without native calls");
    CheckEmpty("Done at action 1 makes no native calls");

    for (const std::uint8_t collectionResult : {std::uint8_t{0}, std::uint8_t{6}}) {
        PrepareObject(object, context, 4);
        collectionResults.push_back(collectionResult);
        Check(object.ValidateAndExecute_005FE480() == 0, "Goto returns zero in 0x005FE480");
        CheckSequence({EventKind::CollectionEvaluate}, "an out-of-range collection result only invokes evaluation");
        Check(collectionEvents.size() == 1 && collectionEvents[0].list == reinterpret_cast<ListItem *>(activeListStorage) &&
                  collectionEvents[0].fieldCAtCall == 4,
              "Goto evaluates collection +0x34 before changing action");
        Check(setActionEvents.empty(), "an out-of-range collection result does not call slot +0x5C");
    }

    for (const std::uint8_t collectionResult : {std::uint8_t{1}, std::uint8_t{5}}) {
        PrepareObject(object, context, 4);
        collectionResults.push_back(collectionResult);
        Check(object.ValidateAndExecute_005FE480() == 0, "a handled collection result still returns zero");
        CheckSequence({EventKind::CollectionEvaluate, EventKind::SetAction}, "evaluation precedes slot +0x5C");
        CheckSetAction(0, 2, 4, "Goto changes to Wait through slot +0x5C");
    }

    PrepareObject(object, context, 13);
    Check(object.ValidateAndExecute_005FE480() == 3, "Failed at action 13 returns three");
    CheckSequence({EventKind::ContextSlot170, EventKind::SetAction}, "Failed first notifies context slot +0x170");
    Check(context170Events.size() == 1 && context170Events[0].object == &context && context170Events[0].field04First == kField04 &&
              context170Events[0].field04Second == kField04 && context170Events[0].eventCode == kContextEvent1F9 &&
              context170Events[0].category == kCategory && context170Events[0].argument5 == 0 && context170Events[0].argument6 == 0 &&
              context170Events[0].fieldCAtCall == 13,
          "Failed passes two copies of context +0x04, code 0x1F9, category 0x266, and two zeros");
    CheckSetAction(0, 2, 13, "Failed changes to Wait after context slot +0x170");

    PrepareObject(object, context, 6);
    resolvePointResults = {kPrimaryPoint, kSecondaryPoint};
    primaryQueryResults = {1};
    slot60Results = {1};
    secondaryTestResults = {true};
    Check(object.ValidateAndExecute_005FE480() == 0, "Work at action 6 returns zero");
    CheckSequence({EventKind::ResolvePoint, EventKind::PrimaryPositionQuery, EventKind::VirtualSlot60, EventKind::ResolvePoint,
                   EventKind::SecondaryPositionTest, EventKind::ResolverSlot124, EventKind::SetAction},
                  "the fully successful Work path resolves, queries twice, tests, notifies 0x206, and sets Wait");
    Check(primaryQueryEvents.size() == 1 && primaryQueryEvents[0].object == &context && primaryQueryEvents[0].point == kPrimaryPoint &&
              primaryQueryEvents[0].mask == kMask && primaryQueryEvents[0].fieldCAtCall == 6,
          "Work resolves the first point and calls 0x004D3740 with mask 0x40000000");
    Check(slot60Events.size() == 1 && slot60Events[0].self == &object && slot60Events[0].result == 1,
          "Work invokes virtual slot +0x60 after the first positive counter");
    Check(secondaryTestEvents.size() == 1 && secondaryTestEvents[0].object == &context && secondaryTestEvents[0].point == kSecondaryPoint &&
              secondaryTestEvents[0].fieldCAtCall == 6,
          "Work resolves the second point and passes it to 0x004D3070");
    CheckResolverEvent(0, kResolverEvent206, "the positive secondary test notifies slot +0x124 with code 0x206");
    CheckSetAction(0, 2, 6, "the positive Work path finally changes action to Wait");

    PrepareObject(object, context, 6);
    resolvePointResults = {kPrimaryPoint};
    primaryQueryResults = {0};
    Check(object.ValidateAndExecute_005FE480() == 0, "Work still returns zero after a failed first position query");
    CheckSequence({EventKind::ResolvePoint, EventKind::PrimaryPositionQuery, EventKind::ResolverSlot124, EventKind::SetAction},
                  "a zero result from 0x004D3740 skips slot +0x60 and notifies 0x207");
    Check(slot60Events.empty(), "a zero first-query result suppresses slot +0x60");
    CheckResolverEvent(0, kResolverEvent207, "a zero first-query result notifies code 0x207");

    PrepareObject(object, context, 6);
    resolvePointResults = {-1, kSecondaryPoint};
    slot60Results = {1};
    secondaryTestResults = {false};
    Check(object.ValidateAndExecute_005FE480() == 0, "Work returns zero when the secondary position test fails");
    CheckSequence({EventKind::ResolvePoint, EventKind::VirtualSlot60, EventKind::ResolvePoint, EventKind::SecondaryPositionTest,
                   EventKind::ResolverSlot124, EventKind::SetAction},
                  "a missing first point suppresses 0x004D3740, but a failed secondary test still notifies 0x207");
    Check(primaryQueryEvents.empty(), "the -1 first point suppresses 0x004D3740");
    CheckResolverEvent(0, kResolverEvent207, "a false secondary position test notifies code 0x207");

    PrepareObject(object, context, 6);
    resolvePointResults = {kPrimaryPoint};
    primaryQueryResults = {1};
    context.field24 = nullptr;
    Check(object.ValidateAndExecute_005FE480() == 0, "Work returns zero when context +0x24 is null");
    CheckSequence({EventKind::ResolvePoint, EventKind::PrimaryPositionQuery, EventKind::SetAction},
                  "a null context +0x24 suppresses slot +0x60 and the resolver callback");
    Check(resolverEvents.empty(), "a null context +0x24 suppresses resolver slot +0x124");
    context.field24 = activeCounter;

    PrepareObject(object, context, 6);
    resolvePointResults = {kPrimaryPoint, kSecondaryPoint};
    primaryQueryResults = {1};
    slot60Results = {1};
    secondaryTestResults = {true};
    slot60ClearsCounter = true;
    Check(object.ValidateAndExecute_005FE480() == 0, "Work returns zero when slot +0x60 clears context +0x24");
    CheckSequence({EventKind::ResolvePoint, EventKind::PrimaryPositionQuery, EventKind::VirtualSlot60, EventKind::ResolvePoint,
                   EventKind::SecondaryPositionTest, EventKind::SetAction},
                  "a context +0x24 cleared by slot +0x60 suppresses resolver slot +0x124");
    Check(resolverEvents.empty(), "the second null context +0x24 check suppresses the resolver callback");
    context.field24 = activeCounter;

    const std::vector<std::pair<std::vector<std::uint8_t>, bool> > terrainCases = {
        {std::vector<std::uint8_t>{1}, false},
        {std::vector<std::uint8_t>{2, 0x16}, false},
        {std::vector<std::uint8_t>{2, 3, 0x17}, false},
        {std::vector<std::uint8_t>{0, 0, 0}, true},
    };
    for (const auto &testCase : terrainCases) {
        PrepareObject(object, context, 6);
        resolvePointResults = {-1};
        slot60Results = {0};
        terrainResults = testCase.first;
        const size_t conversionCount = testCase.first.size() * 2;
        for (size_t index = 0; index < conversionCount; ++index) {
            floatToIntResults.push_back(index % 2 == 0 ? kConvertedY : kConvertedX);
        }

        Check(object.ValidateAndExecute_005FE480() == 0, "Work returns zero in every terrain-result path");
        Check(floatToIntEvents.size() == conversionCount, "each terrain trial converts Y and then X in order");
        for (size_t index = 0; index < testCase.first.size(); ++index) {
            CheckTerrainIteration(index * 2, index, "each terrain trial converts and passes Y then X to 0x00584E00");
        }
        if (testCase.second) {
            CheckSequence({EventKind::ResolvePoint, EventKind::VirtualSlot60, EventKind::FloatToInt, EventKind::FloatToInt, EventKind::TerrainType,
                           EventKind::FloatToInt, EventKind::FloatToInt, EventKind::TerrainType, EventKind::FloatToInt, EventKind::FloatToInt,
                           EventKind::TerrainType, EventKind::ResolverSlot124, EventKind::SetAction},
                          "a nonterminal third terrain result notifies 0x207 and then sets Wait");
            CheckResolverEvent(0, kResolverEvent207, "three nonterminal terrain results notify code 0x207");
        } else {
            Check(terrainEvents.size() == testCase.first.size(), "terminal terrain results stop further terrain trials");
            Check(resolverEvents.empty(), "terminal terrain results suppress resolver slot +0x124");
            CheckSetAction(0, 2, 6, "every terrain-result path still changes action to Wait");
        }
    }

    PrepareObject(object, context, 6);
    object.m_field20 = static_cast<std::int32_t>(0xBF800000);
    resolvePointResults = {-1};
    slot60Results = {0};
    Check(object.ValidateAndExecute_005FE480() == 0, "Work returns zero for the exact -1.0f coordinate");
    Check(floatToIntEvents.empty(), "the exact -1.0f coordinate suppresses both float conversions");
    Check(terrainEvents.empty(), "the exact -1.0f coordinate suppresses 0x00584E00");
    CheckResolverEvent(0, kResolverEvent207, "the exact -1.0f coordinate still notifies code 0x207");
    CheckSetAction(0, 2, 6, "the exact -1.0f coordinate still changes action to Wait");

    std::cout << "PASS: SubList validation and execution at 0x005FE480 through 0x005FE65F\n";
    return 0;
}
