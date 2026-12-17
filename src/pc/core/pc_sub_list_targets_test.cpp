// Native behavior coverage for 0x005FDDF0, 0x005FDE00, 0x005FDE40,
// 0x005FDE90, and 0x005FDF10.

#include "sub_list.h"

#include "pc_sub_list_test_virtuals.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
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
    std::int32_t integer;
    std::uint16_t word;
    std::uint32_t flags;
};

std::vector<Event> events;
bool collectionItemReturnValue = true;
void *resolvedTargetForLookup = nullptr;

void Record(const std::string &kind, void *argument04 = nullptr, void *argument08 = nullptr, std::int32_t integer = 0, std::uint16_t word = 0,
            std::uint32_t flags = 0) {
    events.push_back({kind, argument04, argument08, integer, word, flags});
}

bool EventIs(const Event &event, const char *kind, void *argument04 = nullptr, void *argument08 = nullptr, std::int32_t integer = 0,
             std::uint16_t word = 0, std::uint32_t flags = 0) {
    return event.kind == kind && event.argument04 == argument04 && event.argument08 == argument08 && event.integer == integer && event.word == word &&
           event.flags == flags;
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

std::int32_t TargetField(void *target) {
    return static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(target));
}

void *TargetPointer(std::int32_t fieldValue) {
    return reinterpret_cast<void *>(static_cast<std::uintptr_t>(fieldValue));
}

struct TestCollection {
    void *vtable;
    void *context;
    void *firstItemAt08;
};

struct TestLookupContext {
    int unused;
};

} // namespace

extern "C" {

void CallSubListSetField10Method_005FDE90(SubList *self, void *target) {
    Record("setField10", self, target);
    self->SetField10_005FDE90(target);
}

void CallSubListSetField14Method_005FDF10(SubList *self, void *target) {
    Record("setField14", self, target);
    self->SetField14_005FDF10(target);
}

bool CallSubListFirstCollectionItemMethod_005FDE40(void *item) {
    Record("firstCollectionItem", item);
    return collectionItemReturnValue;
}

void *ResolveTargetById_00411460(void *lookupContext, std::int32_t identifier) {
    Record("resolveTarget", lookupContext, nullptr, identifier);
    return resolvedTargetForLookup;
}

void InvokeTargetDetachMethodD0(void *target, void *context) {
    Record("detachTarget", target, context);
}

void InvokeTargetAttachMethodCC(void *target, void *context, std::uint16_t word04, std::uint32_t flags) {
    Record("attachTarget", target, context, 0, word04, flags);
}

} // extern "C"

int main() {
    static_assert(offsetof(PCSubListResolverSource, lookupContextAt8C) == 0x8C);
    static_assert(offsetof(PCSubListTarget, identifier) == 0x04);
    static_assert(offsetof(PCSubListTarget, stateAt48) == 0x48);
    static_assert(offsetof(SubList, m_field10) == 0x10);
    static_assert(offsetof(SubList, m_field14) == 0x14);
    static_assert(offsetof(SubList, m_field18) == 0x18);
    static_assert(offsetof(SubList, m_field1C) == 0x1C);
    static_assert(offsetof(SubList, m_field34) == 0x34);

    SubList object{};
    resolvedTargetForLookup = nullptr;
    Seed(object);
    int ignoredOne = 1;
    int ignoredTwo = 2;
    Check(object.ReturnFalseTwoArguments_005FDDF0(&ignoredOne, &ignoredTwo) == false, "0x005FDDF0 returns false and ignores both arguments");
    Check(object.ReturnFalseTwoArguments_005FDDF0(nullptr, nullptr) == false, "0x005FDDF0 also returns false for null arguments");

    PCSubListStreamContext context{};
    PCSubListResolverSource resolverSource{};
    TestLookupContext lookupContext{};
    resolverSource.lookupContextAt8C = &lookupContext;
    context.entitySourceAt0C = &resolverSource;

    PCSubListTarget targetA{};
    targetA.identifier = 0x111;
    targetA.stateAt48 = 7;
    PCSubListTarget targetB{};
    targetB.identifier = 0x222;
    targetB.stateAt48 = 7;
    PCSubListTarget ineligibleTarget{};
    ineligibleTarget.identifier = 0x333;
    ineligibleTarget.stateAt48 = 6;

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field4_short = 0x1234;
    object.m_field10 = TargetField(&targetA);
    object.m_field18 = targetA.identifier;
    object.m_field14 = TargetField(&ineligibleTarget);
    object.m_field1C = ineligibleTarget.identifier;
    resolvedTargetForLookup = &targetA;
    events.clear();

    Check(object.InvalidateTargets_005FDE00() == true, "0x005FDE00 returns true");
    Check(object.m_field10 == TargetField(nullptr), "0x005FDE00 clears +0x10 when its target state is at least seven");
    Check(object.m_field18 == -1, "0x005FDE00 gives +0x10 a null target and -1 identifier");
    Check(object.m_field14 == TargetField(&ineligibleTarget), "0x005FDE00 leaves +0x14 unchanged when its target state is below seven");
    Check(events.size() == 3, "0x005FDE00 invokes only the eligible +0x10 setter");
    Check(EventIs(events[0], "setField10", &object, nullptr) && EventIs(events[1], "resolveTarget", &lookupContext, nullptr, targetA.identifier) &&
              EventIs(events[2], "detachTarget", resolvedTargetForLookup, &context),
          "0x005FDE00 reaches the +0x10 setter through the observed virtual slot");

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field10 = TargetField(&ineligibleTarget);
    object.m_field14 = TargetField(&targetB);
    object.m_field1C = targetB.identifier;
    resolvedTargetForLookup = &targetB;
    events.clear();
    Check(object.InvalidateTargets_005FDE00() == true, "0x005FDE00 returns true on the reverse eligibility case");
    Check(object.m_field10 == TargetField(&ineligibleTarget), "0x005FDE00 leaves +0x10 unchanged when its target state is below seven");
    Check(object.m_field14 == TargetField(nullptr), "0x005FDE00 clears +0x14 when its target state is at least seven");
    Check(object.m_field1C == -1, "0x005FDE00 gives +0x14 a null target and -1 identifier");
    Check(events.size() == 3, "0x005FDE00 invokes only the eligible +0x14 setter");
    Check(EventIs(events[0], "setField14", &object, nullptr) && EventIs(events[1], "resolveTarget", &lookupContext, nullptr, targetB.identifier) &&
              EventIs(events[2], "detachTarget", resolvedTargetForLookup, &context),
          "0x005FDE00 reaches the +0x14 setter through the observed virtual slot");

    TestCollection collection{};
    int firstItem = 0x99;
    void *firstItemPointer = &firstItem;

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field10 = TargetField(&targetA);
    object.m_field18 = targetA.identifier;
    object.m_field14 = TargetField(&targetB);
    object.m_field1C = targetB.identifier;
    object.m_field34 = reinterpret_cast<ListItem *>(&collection);
    collection.firstItemAt08 = firstItemPointer;
    resolvedTargetForLookup = &targetA;
    events.clear();
    collectionItemReturnValue = true;
    Check(object.InvalidateTargetsAndEvaluateCollection_005FDE40() == true, "0x005FDE40 returns the collection item method's true result");
    Check(object.m_field10 == TargetField(nullptr) && object.m_field14 == TargetField(nullptr), "0x005FDE40 conditionally clears both targets");
    Check(EventIs(events[6], "firstCollectionItem", firstItemPointer),
          "0x005FDE40 evaluates the collection's first item after clearing both targets");

    Seed(object);
    object.m_field10 = TargetField(&ineligibleTarget);
    object.m_field14 = TargetField(&ineligibleTarget);
    object.m_field34 = reinterpret_cast<ListItem *>(&collection);
    collection.firstItemAt08 = nullptr;
    object.m_fieldC = 1;
    resolvedTargetForLookup = nullptr;
    events.clear();
    Check(object.InvalidateTargetsAndEvaluateCollection_005FDE40() == true, "0x005FDE40 returns true when the collection is empty and +0x0C is one");
    Check(events.empty(), "0x005FDE40 makes no virtual or dependency calls for empty ineligible targets");
    object.m_fieldC = 0;
    Check(object.InvalidateTargetsAndEvaluateCollection_005FDE40() == false,
          "0x005FDE40 returns false when the collection is empty and +0x0C is zero");

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field4_short = 0x1234;
    object.m_field10 = TargetField(nullptr);
    object.m_field18 = 0;
    events.clear();
    object.SetField10_005FDE90(&targetA);
    Check(object.m_field10 == TargetField(&targetA), "0x005FDE90 stores a new non-null target at +0x10");
    Check(object.m_field18 == static_cast<std::int32_t>(targetA.identifier), "0x005FDE90 stores the new target identifier at +0x18");
    Check(events.size() == 1, "0x005FDE90 does not resolve an old target when +0x10 is null");
    Check(EventIs(events[0], "attachTarget", &targetA, &context, 0, 0x1234, 0), "0x005FDE90 attaches the new target with context, +0x04, and zero");

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field4_short = 0x2345;
    object.m_field10 = TargetField(&targetA);
    object.m_field18 = targetA.identifier;
    resolvedTargetForLookup = &targetA;
    events.clear();
    object.SetField10_005FDE90(&targetB);
    Check(object.m_field10 == TargetField(&targetB), "0x005FDE90 replaces an old target at +0x10");
    Check(object.m_field18 == targetB.identifier, "0x005FDE90 replaces the identifier at +0x18");
    Check(events.size() == 3, "0x005FDE90 resolves, detaches, and attaches when both targets differ");
    Check(EventIs(events[0], "resolveTarget", &lookupContext, nullptr, targetA.identifier) &&
              EventIs(events[1], "detachTarget", &targetA, &context) && EventIs(events[2], "attachTarget", &targetB, &context, 0, 0x2345, 0),
          "0x005FDE90 orders old resolution, old detach, and new attach correctly");

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field10 = TargetField(&targetA);
    object.m_field18 = targetA.identifier;
    resolvedTargetForLookup = &targetA;
    events.clear();
    object.SetField10_005FDE90(nullptr);
    Check(object.m_field10 == TargetField(nullptr), "0x005FDE90 stores null at +0x10");
    Check(object.m_field18 == -1, "0x005FDE90 stores -1 at +0x18 for a null target");
    Check(events.size() >= 2, "0x005FDE90 resolves an old target before storing null");
    Check(EventIs(events[0], "resolveTarget", &lookupContext, nullptr, targetA.identifier),
          "0x005FDE90 resolves the old target before replacing it with null");
    Check(events.size() == 2 && EventIs(events[1], "detachTarget", &targetA, &context),
          "0x005FDE90 detaches a resolved old target before replacing it with null");

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field10 = TargetField(&targetA);
    object.m_field18 = targetA.identifier;
    resolvedTargetForLookup = nullptr;
    events.clear();
    object.SetField10_005FDE90(&targetA);
    Check(object.m_field10 == TargetField(&targetA), "0x005FDE90 leaves +0x10 unchanged when the target is equal");
    Check(object.m_field18 == targetA.identifier, "0x005FDE90 leaves +0x18 unchanged when the target is equal");
    Check(events.empty(), "0x005FDE90 performs no dependency calls when the target is equal");

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field4_short = 0x3456;
    object.m_field14 = TargetField(nullptr);
    object.m_field1C = 0;
    events.clear();
    object.SetField14_005FDF10(&targetB);
    Check(object.m_field14 == TargetField(&targetB), "0x005FDF10 stores a new non-null target at +0x14");
    Check(object.m_field1C == targetB.identifier, "0x005FDF10 stores the new target identifier at +0x1C");
    Check(events.size() == 1, "0x005FDF10 does not resolve an old target when +0x14 is null");
    Check(EventIs(events[0], "attachTarget", &targetB, &context, 0, 0x3456, 0), "0x005FDF10 attaches the new target with context, +0x04, and zero");

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field14 = TargetField(&targetA);
    object.m_field1C = targetA.identifier;
    resolvedTargetForLookup = &targetA;
    events.clear();
    object.SetField14_005FDF10(nullptr);
    Check(object.m_field14 == TargetField(nullptr), "0x005FDF10 stores null at +0x14");
    Check(object.m_field1C == -1, "0x005FDF10 stores -1 at +0x1C for a null target");
    Check(EventIs(events[0], "resolveTarget", &lookupContext, nullptr, targetA.identifier),
          "0x005FDF10 resolves the old target before replacing it with null");

    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    object.m_field14 = TargetField(&targetB);
    object.m_field1C = targetB.identifier;
    resolvedTargetForLookup = nullptr;
    events.clear();
    object.SetField14_005FDF10(&targetB);
    Check(events.empty(), "0x005FDF10 performs no dependency calls when the target is equal");

    std::cout << "PASS: SubList targets at 0x005FDDF0 through 0x005FDF8F\n";
    return 0;
}
