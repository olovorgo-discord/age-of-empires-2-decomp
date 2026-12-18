// Native behavior coverage for the action setter at 0x005FE2D0.

#include "sub_list.h"

#include "../ui/one_button_tech_tree.h"

#include "pc_sub_list_test_virtuals.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iostream>
#include <vector>

namespace {

using aoe2::pc::TechnologyTreeStateObject;

enum class EventKind : std::uint8_t {
    ClearCollection,
    ContextSlot40,
    CoordinateLookup,
    CoordinateTransform,
    Allocate,
    Construct,
    Add,
    SetActionFallback,
};

struct ClearEvent {
    ListItem *list;
    std::uint8_t fieldCAtCall;
};

struct ContextEvent {
    PCSubListStreamContext *object;
    void *argument;
    std::uint8_t fieldCAtCall;
};

struct LookupEvent {
    void *lookupContext;
    void *source;
    std::uint8_t fieldCAtCall;
};

struct TransformEvent {
    void *lookup;
    std::uint32_t field38Bits;
    std::uint32_t field3CBits;
    float inputX;
    float inputY;
    std::uint8_t fieldCAtCall;
};

struct AllocateEvent {
    std::uint32_t size;
};

struct ConstructEvent {
    void *memory;
    void *context;
    std::uint32_t field20;
    std::uint32_t field24;
    std::uint32_t field28;
    float field40;
    void *field38;
    std::uint8_t fieldCAtCall;
};

struct AddEvent {
    ListItem *list;
    void *item;
    std::uint8_t itemField3CAtCall;
};

struct SetActionFallbackEvent {
    SubList *self;
    std::int32_t action;
    std::uint8_t fieldCAtCall;
};

constexpr std::uint8_t kFill = 0xA5;
constexpr std::uint32_t kActionObjectSize = 0x44;
constexpr float kConstructorField40 = 0.3f;

std::vector<EventKind> events;
std::vector<ClearEvent> clearEvents;
std::vector<ContextEvent> contextEvents;
std::vector<LookupEvent> lookupEvents;
std::vector<TransformEvent> transformEvents;
std::vector<AllocateEvent> allocateEvents;
std::vector<ConstructEvent> constructEvents;
std::vector<AddEvent> addEvents;
std::vector<SetActionFallbackEvent> setActionFallbackEvents;

SubList *activeObject = nullptr;
void *lookupResult = nullptr;
bool transformResult = false;
void *allocationResult = nullptr;
bool constructorReturnsNull = false;

void Record(EventKind event) {
    events.push_back(event);
}

float DecodeFloat(std::uint32_t bits) {
    float value = 0.0f;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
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

void ResetHarness(SubList &object) {
    events.clear();
    clearEvents.clear();
    contextEvents.clear();
    lookupEvents.clear();
    transformEvents.clear();
    allocateEvents.clear();
    constructEvents.clear();
    addEvents.clear();
    setActionFallbackEvents.clear();

    activeObject = &object;
    lookupResult = nullptr;
    transformResult = false;
    allocationResult = nullptr;
    constructorReturnsNull = false;
}

void CheckSequence(std::initializer_list<EventKind> expected, const char *what) {
    Check(events == std::vector<EventKind>(expected), what);
}

void CheckNoConstructionCalls() {
    Check(allocateEvents.empty(), "0x005FE2D0 does not allocate an action object");
    Check(constructEvents.empty(), "0x005FE2D0 does not construct an action object");
    Check(addEvents.empty(), "0x005FE2D0 does not add an action object");
    Check(setActionFallbackEvents.empty(), "0x005FE2D0 does not recursively set Wait");
}

} // namespace
extern "C" TechnologyTreeStateObject *TechnologyTreeStatePointer_007912A0 = nullptr;

extern "C" {

void CallSubListCollectionClear_006015E0(ListItem *list) {
    Record(EventKind::ClearCollection);
    clearEvents.push_back({list, activeObject->m_fieldC});
}

void CallSubListContextObjectSlot40(PCSubListStreamContext *object, void *argument) {
    Record(EventKind::ContextSlot40);
    contextEvents.push_back({object, argument, activeObject->m_fieldC});
}

void *CallSubListCoordinateLookup_0057EE00(void *lookupContext, void *source) {
    Record(EventKind::CoordinateLookup);
    lookupEvents.push_back({lookupContext, source, activeObject->m_fieldC});
    return lookupResult;
}

bool CallSubListCoordinateTransform_0057B7E0(void *lookup, std::uint32_t field38, std::uint32_t field3C, std::uint32_t x, std::uint32_t y,
                                             float *xOut, float *yOut) {
    Record(EventKind::CoordinateTransform);
    Check(xOut != nullptr, "0x005FE2D0 passes a non-null transformed-X destination");
    Check(yOut != nullptr, "0x005FE2D0 passes a non-null transformed-Y destination");

    const float inputX = *xOut;
    const float inputY = *yOut;
    *xOut = 101.5f;
    *yOut = -42.25f;
    transformEvents.push_back({lookup, field38, field3C, inputX, inputY, activeObject->m_fieldC});
    return transformResult;
}

void *AllocateMemory_006137B0(std::uint32_t size) {
    Record(EventKind::Allocate);
    allocateEvents.push_back({size});
    return allocationResult;
}

void *CallSubListActionConstructor_005FFCA0(void *memory, void *context, std::uint32_t field20, std::uint32_t field24, std::uint32_t field28,
                                            float field40, void *field38) {
    Record(EventKind::Construct);
    constructEvents.push_back({memory, context, field20, field24, field28, field40, field38, activeObject->m_fieldC});

    if (constructorReturnsNull) {
        return nullptr;
    }
    return memory;
}

void CallSubListCollectionAdd_00601C20(ListItem *list, void *item) {
    Record(EventKind::Add);
    auto *subList = reinterpret_cast<SubList *>(item);
    addEvents.push_back({list, item, subList->m_field3C});
}

void CallSubListSetAction_005FE2D0(SubList *self, std::int32_t action) {
    Record(EventKind::SetActionFallback);
    setActionFallbackEvents.push_back({self, action, self->m_fieldC});

    // Model the same-class virtual dispatch at slot +0x5C. The recursive Wait
    // call clears the collection again, stores action 2, and invokes context
    // slot +0x40 before returning.
    self->SetAction_005FE2D0(static_cast<std::uint8_t>(action));
}

} // extern "C"

int main() {
    static_assert(offsetof(PCSubListLookupOwner, lookupContextAt74) == 0x74);
    static_assert(offsetof(PCSubListStreamContext, field38Bits) == 0x38);
    static_assert(offsetof(PCSubListStreamContext, field3CBits) == 0x3C);
    static_assert(offsetof(PCSubListWorld, field18) == 0x18);
    static_assert(offsetof(PCSubListWorld, entityGroupsAtFC) == 0xFC);
    static_assert(offsetof(TechnologyTreeStateObject, lookupOwner424) == 0x424);
    static_assert(offsetof(SubList, m_fieldC) == 0x0C);
    static_assert(offsetof(SubList, m_field20) == 0x20);
    static_assert(offsetof(SubList, m_field24) == 0x24);
    static_assert(offsetof(SubList, m_field28) == 0x28);
    static_assert(offsetof(SubList, m_field30) == 0x30);
    static_assert(offsetof(SubList, m_field34) == 0x34);

    SubList object;
    PCSubListStreamContext context{};
    PCSubListWorld world{};
    PCSubListLookupOwner lookupOwner{};
    TechnologyTreeStateObject globalState{};
    SubList constructedObject{};
    alignas(void *) unsigned char listStorage[0x10]{};
    alignas(void *) unsigned char masterStorage[0x40]{};

    int lookupContextValue = 0x1357;
    void *lookupContext = &lookupContextValue;
    lookupOwner.lookupContextAt74 = lookupContext;
    globalState.lookupOwner424 = &lookupOwner;
    TechnologyTreeStatePointer_007912A0 = &globalState;

    context.worldAt08 = &world;
    context.field38Bits = 0x11111111;
    context.field3CBits = 0x22222222;
    world.field18 = reinterpret_cast<void *>(0x33333333);
    auto *masterField34 = reinterpret_cast<void **>(masterStorage + 0x34);
    *masterField34 = reinterpret_cast<void *>(0x44444444);

    // Unsupported actions only clear the collection and store the action byte.
    Seed(object);
    ResetHarness(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field34 = reinterpret_cast<ListItem *>(listStorage);
    object.m_fieldC = 0x55;
    object.SetAction_005FE2D0(7);
    Check(object.m_fieldC == 7, "0x005FE2D0 stores an unsupported action at +0x0C");
    CheckSequence({EventKind::ClearCollection}, "unsupported action only clears the collection");
    Check(clearEvents.size() == 1 && clearEvents[0].list == reinterpret_cast<ListItem *>(listStorage) && clearEvents[0].fieldCAtCall == 0x55,
          "0x005FE2D0 clears +0x34 before storing the new action byte");
    CheckNoConstructionCalls();
    Check(contextEvents.empty(), "unsupported action does not invoke context slot +0x40");

    // Wait clears first, stores action 2, then invokes context slot +0x40.
    Seed(object);
    ResetHarness(object);
    context.field04 = 0x55667788;
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field34 = reinterpret_cast<ListItem *>(listStorage);
    object.m_fieldC = 0x66;
    object.SetAction_005FE2D0(2);
    Check(object.m_fieldC == 2, "Wait stores action 2 at +0x0C");
    CheckSequence({EventKind::ClearCollection, EventKind::ContextSlot40}, "Wait clears the collection and invokes context slot +0x40");
    Check(clearEvents.size() == 1 && clearEvents[0].fieldCAtCall == 0x66, "Wait clears +0x34 before storing action 2");
    Check(contextEvents.size() == 1 && contextEvents[0].object == &context && contextEvents[0].argument == world.field18 &&
              contextEvents[0].fieldCAtCall == 2,
          "Wait passes the context object and world +0x18 to context slot +0x40");
    CheckNoConstructionCalls();
    Check(lookupEvents.empty(), "Wait does not perform a coordinate lookup");

    // Goto performs a successful coordinate transform and constructs with the
    // non-null master object's +0x34 value.
    Seed(object);
    ResetHarness(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field34 = reinterpret_cast<ListItem *>(listStorage);
    object.m_fieldC = 0x44;
    object.m_field20_float = 10.5f;
    object.m_field24_float = -3.25f;
    object.m_field28_float = 7.75f;
    object.m_field30 = masterStorage;
    lookupResult = reinterpret_cast<void *>(0x66778899);
    transformResult = true;
    allocationResult = &constructedObject;
    constructedObject.m_field3C = 0x77;

    object.SetAction_005FE2D0(4);
    Check(object.m_fieldC == 4, "Goto stores action 4 at +0x0C");
    Check(object.m_field20_float == 101.5f, "Goto stores the transformed X coordinate at +0x20");
    Check(object.m_field24_float == -42.25f, "Goto stores the transformed Y coordinate at +0x24");
    Check(object.m_field28_float == 7.75f, "Goto preserves +0x28 for the constructor");
    CheckSequence({EventKind::ClearCollection, EventKind::CoordinateLookup, EventKind::CoordinateTransform, EventKind::Allocate, EventKind::Construct,
                   EventKind::Add},
                  "Goto clears, resolves, transforms, allocates, constructs, and adds");
    Check(clearEvents.size() == 1 && clearEvents[0].fieldCAtCall == 0x44, "Goto clears +0x34 before storing action 4");
    Check(lookupEvents.size() == 1 && lookupEvents[0].lookupContext == lookupContext && lookupEvents[0].source == &world &&
              lookupEvents[0].fieldCAtCall == 4,
          "Goto follows global +0x424, owner +0x74, and passes world +0x08 to 0x0057EE00");
    Check(transformEvents.size() == 1 && transformEvents[0].lookup == lookupResult && transformEvents[0].field38Bits == context.field38Bits &&
              transformEvents[0].field3CBits == context.field3CBits,
          "Goto passes the lookup result and raw context fields +0x38 and +0x3C to 0x0057B7E0");
    Check(transformEvents[0].inputX == 10.5f && transformEvents[0].inputY == -3.25f,
          "0x0057B7E0 receives the original +0x20 and +0x24 values as output seeds");
    Check(allocateEvents.size() == 1 && allocateEvents[0].size == kActionObjectSize, "Goto allocates one 0x44-byte action object");
    Check(constructEvents.size() == 1 && constructEvents[0].memory == &constructedObject && constructEvents[0].context == &context &&
              DecodeFloat(constructEvents[0].field20) == 101.5f && DecodeFloat(constructEvents[0].field24) == -42.25f &&
              DecodeFloat(constructEvents[0].field28) == 7.75f && constructEvents[0].field40 == kConstructorField40 &&
              constructEvents[0].field38 == *masterField34 && constructEvents[0].fieldCAtCall == 4,
          "Goto constructs the action object with transformed coordinates, 0.3f, and master +0x34");
    Check(addEvents.size() == 1 && addEvents[0].list == reinterpret_cast<ListItem *>(listStorage) && addEvents[0].item == &constructedObject &&
              addEvents[0].itemField3CAtCall == 0x77,
          "Goto adds through 0x00601C20 before setting the new object's +0x3C byte");
    Check(constructedObject.m_field3C == 1, "Goto sets the new action object's +0x3C byte to one");
    Check(setActionFallbackEvents.empty(), "successful Goto construction does not recursively set Wait");

    // A missing lookup skips the coordinate transform and uses world +0x18 when
    // no master object is present.
    Seed(object);
    ResetHarness(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field34 = reinterpret_cast<ListItem *>(listStorage);
    object.m_fieldC = 0x11;
    object.m_field20_float = -12.5f;
    object.m_field24_float = 13.5f;
    object.m_field28_float = 14.5f;
    object.m_field30 = nullptr;
    lookupResult = nullptr;
    allocationResult = &constructedObject;
    constructedObject.m_field3C = 0x88;

    object.SetAction_005FE2D0(11);
    Check(object.m_fieldC == 11, "Move stores action 11 at +0x0C");
    Check(object.m_field20_float == -12.5f && object.m_field24_float == 13.5f, "a missing coordinate lookup leaves +0x20 and +0x24 unchanged");
    CheckSequence({EventKind::ClearCollection, EventKind::CoordinateLookup, EventKind::Allocate, EventKind::Construct, EventKind::Add},
                  "Move clears, misses the lookup, allocates, constructs, and adds");
    Check(transformEvents.empty(), "a missing coordinate lookup suppresses 0x0057B7E0");
    Check(constructEvents.size() == 1 && DecodeFloat(constructEvents[0].field20) == -12.5f && DecodeFloat(constructEvents[0].field24) == 13.5f &&
              DecodeFloat(constructEvents[0].field28) == 14.5f && constructEvents[0].field40 == kConstructorField40 &&
              constructEvents[0].field38 == world.field18 && constructEvents[0].fieldCAtCall == 11,
          "Move uses world +0x18 as the constructor's sixth stack argument when +0x30 is null");
    Check(addEvents.size() == 1 && addEvents[0].itemField3CAtCall == 0x88, "Move adds the action object before changing +0x3C");
    Check(constructedObject.m_field3C == 1, "Move sets the new action object's +0x3C byte to one");

    // A false coordinate transform still calls the helper and may write its
    // output addresses, but 0x005FE2D0 retains the original coordinates.
    // Allocation failure recursively invokes slot +0x5C with Wait.
    Seed(object);
    ResetHarness(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field34 = reinterpret_cast<ListItem *>(listStorage);
    object.m_fieldC = 0x22;
    object.m_field20_float = 21.5f;
    object.m_field24_float = -22.5f;
    object.m_field28_float = 23.5f;
    object.m_field30 = masterStorage;
    lookupResult = reinterpret_cast<void *>(0x778899AA);
    transformResult = false;
    allocationResult = nullptr;

    object.SetAction_005FE2D0(11);
    Check(object.m_fieldC == 2, "allocation failure recursively sets Wait, which stores action 2 at +0x0C");
    Check(object.m_field20_float == 21.5f && object.m_field24_float == -22.5f, "a false coordinate transform leaves +0x20 and +0x24 unchanged");
    CheckSequence({EventKind::ClearCollection, EventKind::CoordinateLookup, EventKind::CoordinateTransform, EventKind::Allocate,
                   EventKind::SetActionFallback, EventKind::ClearCollection, EventKind::ContextSlot40},
                  "Move clears, resolves, transforms, fails allocation, and recursively runs Wait");
    Check(transformEvents.size() == 1 && transformEvents[0].inputX == 21.5f && transformEvents[0].inputY == -22.5f,
          "a false transform still receives the original coordinates as output seeds");
    Check(allocateEvents.size() == 1, "allocation is attempted exactly once");
    Check(constructEvents.empty() && addEvents.empty(), "allocation failure suppresses construction and add");
    Check(setActionFallbackEvents.size() == 1 && setActionFallbackEvents[0].self == &object && setActionFallbackEvents[0].action == 2 &&
              setActionFallbackEvents[0].fieldCAtCall == 11,
          "allocation failure invokes slot +0x5C on this object with Wait after retaining action 11");
    Check(clearEvents.size() == 2 && clearEvents[0].fieldCAtCall == 0x22 && clearEvents[1].fieldCAtCall == 11,
          "the recursive Wait call clears the collection again while action 11 is still stored");
    Check(contextEvents.size() == 1 && contextEvents[0].object == &context && contextEvents[0].argument == world.field18 &&
              contextEvents[0].fieldCAtCall == 2,
          "the recursive Wait call invokes context slot +0x40 on the context object with world +0x18");

    // A constructor that returns null follows the same recursive Wait path as
    // allocation failure, even though allocation itself succeeded.
    Seed(object);
    ResetHarness(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field34 = reinterpret_cast<ListItem *>(listStorage);
    object.m_fieldC = 0x33;
    object.m_field20_float = 31.5f;
    object.m_field24_float = -32.5f;
    object.m_field28_float = 33.5f;
    object.m_field30 = nullptr;
    lookupResult = nullptr;
    allocationResult = &constructedObject;
    constructorReturnsNull = true;

    object.SetAction_005FE2D0(4);
    Check(object.m_fieldC == 2, "a null constructor result recursively stores Wait at +0x0C");
    Check(object.m_field20_float == 31.5f && object.m_field24_float == -32.5f,
          "a missing lookup and null constructor leave +0x20 and +0x24 unchanged");
    CheckSequence({EventKind::ClearCollection, EventKind::CoordinateLookup, EventKind::Allocate, EventKind::Construct, EventKind::SetActionFallback,
                   EventKind::ClearCollection, EventKind::ContextSlot40},
                  "Goto clears, misses the lookup, constructs null, and recursively runs Wait");
    Check(allocateEvents.size() == 1 && allocateEvents[0].size == kActionObjectSize,
          "the null-constructor case still allocates one 0x44-byte object");
    Check(constructEvents.size() == 1 && constructEvents[0].memory == &constructedObject && constructEvents[0].context == &context &&
              constructEvents[0].field38 == world.field18 && constructEvents[0].fieldCAtCall == 4,
          "the null-constructor case passes the full constructor argument set before returning null");
    Check(addEvents.empty(), "a null constructor result suppresses collection add");
    Check(setActionFallbackEvents.size() == 1 && setActionFallbackEvents[0].self == &object && setActionFallbackEvents[0].action == 2 &&
              setActionFallbackEvents[0].fieldCAtCall == 4,
          "a null constructor result invokes slot +0x5C with Wait after storing action 4");
    Check(clearEvents.size() == 2 && clearEvents[0].fieldCAtCall == 0x33 && clearEvents[1].fieldCAtCall == 4,
          "the recursive Wait call clears again while action 4 is still stored");
    Check(contextEvents.size() == 1 && contextEvents[0].fieldCAtCall == 2,
          "the recursive Wait call reaches context slot +0x40 after a null constructor result");

    std::cout << "PASS: SubList action setter at 0x005FE2D0 through 0x005FE47F\n";
    return 0;
}
