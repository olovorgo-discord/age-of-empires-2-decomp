// Native behavior coverage for 0x005FBE10 through 0x005FBF6F.

#include "conai.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

using aoe2::pc::ConAIComponent;
using aoe2::pc::ConAIObject;

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kSeed = 0xA5;
constexpr std::uint32_t kNoMatch = 0xFFFFFFFFu;
constexpr std::uint32_t kGetter005812D0 = 0x005812D0;
constexpr std::uint32_t kMethod005CA680 = 0x005CA680;

struct ExternalCall {
    std::uint32_t method;
    ConAIObject *object;
    std::uint32_t value;
};

std::vector<ExternalCall> externalCalls;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void Seed(ConAIObject &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kSeed);
}

void Seed(ConAIComponent &component) {
    std::fill(reinterpret_cast<std::uint8_t *>(&component), reinterpret_cast<std::uint8_t *>(&component) + sizeof(component), kSeed);
}

void InitializeItem(ConAIObject &item, float x, float y, std::uint32_t field0CValue) {
    Seed(item);
    item.field50 = x;
    item.field54 = y;
    item.field0C = field0CValue;
    item.field74 = field0CValue + 10;
    item.field78 = field0CValue + 20;
    item.field7C = 3;
}

void LinkFirstList(ConAIComponent &component, ConAIObject *items, std::size_t itemCount) {
    ConAIObject &sentinel = component.fieldF4;
    sentinel.field6C = itemCount == 0 ? &sentinel : &items[0];
    sentinel.field70 = itemCount == 0 ? &sentinel : &items[itemCount - 1];

    for (std::size_t index = 0; index < itemCount; ++index) {
        items[index].field6C = index + 1 == itemCount ? &sentinel : &items[index + 1];
        items[index].field70 = index == 0 ? &sentinel : &items[index - 1];
    }
}

void ResetFixture(ConAIComponent &component, ConAIObject (&items)[3]) {
    component = ConAIComponent{};
    Seed(component);
    InitializeItem(items[0], 1.0f, 2.0f, 100);
    InitializeItem(items[1], 1.0f, 2.0f, 200);
    InitializeItem(items[2], 3.0f, 4.0f, 300);
    component.fieldF0 = 0;
    component.field174 = 0x12345678;
    component.field178.field6C = reinterpret_cast<void *>(0x11111111u);
    component.field178.field70 = reinterpret_cast<void *>(0x22222222u);
    LinkFirstList(component, items, 3);
    externalCalls.clear();
}

void CheckUntouchedSecondList(const ConAIComponent &component) {
    Check(component.field174 == 0x12345678, "the query methods leave the second-list count unchanged");
    Check(component.field178.field6C == reinterpret_cast<void *>(0x11111111u) && component.field178.field70 == reinterpret_cast<void *>(0x22222222u),
          "the query methods leave both second-list sentinel links unchanged");
}

void CheckExternalCall(std::size_t index, std::uint32_t method, ConAIObject *object, std::uint32_t value, const char *what) {
    Check(index < externalCalls.size(), what);
    if (index >= externalCalls.size()) {
        return;
    }

    Check(externalCalls[index].method == method, what);
    Check(externalCalls[index].object == object, what);
    Check(externalCalls[index].value == value, what);
}

} // namespace

extern "C" {

void FreeMemory_006137BE(void *pointer) {
    (void)pointer;
}

char *CopyBoundedText_00614D60(char *destination, const char *source, std::uint32_t count) {
    (void)source;
    (void)count;
    return destination;
}

std::uint32_t CallConAIObjectGetter005812D0(ConAIObject *object) {
    externalCalls.push_back({kGetter005812D0, object, 0});
    return object->field0C;
}

void CallConAIObjectMethod_005CA680(ConAIObject *object, std::uint32_t value) {
    externalCalls.push_back({kMethod005CA680, object, value});
}

} // extern "C"

int main() {
    static_assert(sizeof(ConAIComponent) == 0x314);
    static_assert(offsetof(ConAIComponent, fieldF0) == 0x0F0);

    ConAIComponent component{};
    ConAIObject items[3];
    ResetFixture(component, items);

    ConAIObject query;
    Seed(query);
    query.field50 = 1.0f;
    query.field54 = 2.0f;
    query.field0C = 999;

    component.MatchQuerySetField78_005FBE10(&query, 77);
    Check(items[0].field78 == 77, "0x005FBE10 updates the first matching item's field at +0x78");
    Check(items[1].field78 == 220, "0x005FBE10 does not update a later duplicate match");
    Check(items[2].field78 == 320, "0x005FBE10 does not update a non-matching item");
    Check(items[0].field74 == 110 && items[0].field7C == 3, "0x005FBE10 changes only +0x78 on the matched item");
    Check(component.fieldF0 == 0, "0x005FBE10 leaves the first-list count unchanged");
    Check(externalCalls.empty(), "0x005FBE10 makes no external getter or method calls");
    CheckUntouchedSecondList(component);

    ResetFixture(component, items);
    query.field50 = 9.0f;
    query.field54 = 9.0f;
    component.MatchQuerySetField78_005FBE10(&query, 88);
    Check(items[0].field78 == 120 && items[1].field78 == 220 && items[2].field78 == 320, "0x005FBE10 changes no item when the query does not match");
    Check(externalCalls.empty(), "0x005FBE10 makes no external calls on a missed query");
    CheckUntouchedSecondList(component);

    ResetFixture(component, items);
    query.field50 = 1.0f;
    query.field54 = 2.0f;
    const std::uint32_t duplicateResult = component.MatchQueryGetField0C_005FBE60(&query, 1);
    Check(duplicateResult == 100, "0x005FBE60 returns the first matching item's field at +0x0C");
    Check(items[0].field74 == 0 && items[0].field78 == 0, "0x005FBE60 clears +0x74 and +0x78 on the matched item");
    Check(items[0].field7C == 2, "0x005FBE60 decrements +0x7C when its second argument is one");
    Check(items[1].field74 == 210 && items[1].field78 == 220 && items[1].field7C == 3, "0x005FBE60 leaves a later duplicate match untouched");
    Check(items[2].field74 == 310 && items[2].field78 == 320 && items[2].field7C == 3, "0x005FBE60 leaves non-matching items untouched");
    Check(externalCalls.size() == 2, "0x005FBE60 calls one getter and one method on a match");
    CheckExternalCall(0, kGetter005812D0, &items[0], 0, "0x005FBE60 calls getter 0x005812D0 first");
    CheckExternalCall(1, kMethod005CA680, &items[0], 0xFFFFFFFFu, "0x005FBE60 calls method 0x005CA680 second with -1");
    Check(component.fieldF0 == 0, "0x005FBE60 leaves the first-list count unchanged");
    CheckUntouchedSecondList(component);

    ResetFixture(component, items);
    query.field50 = 3.0f;
    query.field54 = 4.0f;
    const std::uint32_t uniqueResult = component.MatchQueryGetField0C_005FBE60(&query, 0);
    Check(uniqueResult == 300, "0x005FBE60 returns the unique matching item's field at +0x0C");
    Check(items[2].field74 == 0 && items[2].field78 == 0, "0x005FBE60 clears +0x74 and +0x78 on the unique match");
    Check(items[2].field7C == 3, "0x005FBE60 does not decrement +0x7C when its second argument is zero");
    Check(externalCalls.size() == 2, "0x005FBE60 makes the same two external calls for a zero flag");

    ResetFixture(component, items);
    query.field50 = 9.0f;
    query.field54 = 9.0f;
    const std::uint32_t missedResult = component.MatchQueryGetField0C_005FBE60(&query, 1);
    Check(missedResult == kNoMatch, "0x005FBE60 returns -1 when no item matches");
    Check(items[0].field74 == 110 && items[0].field78 == 120 && items[0].field7C == 3, "0x005FBE60 changes no item on a missed query");
    Check(externalCalls.empty(), "0x005FBE60 makes no external calls on a missed query");

    ResetFixture(component, items);
    const std::uint32_t positionDuplicateResult = component.MatchPositionGetField0C_005FBEE0(1.0f, 2.0f, 0);
    Check(positionDuplicateResult == 100, "0x005FBEE0 returns the first position match's field at +0x0C");
    Check(items[0].field74 == 0 && items[0].field78 == 0, "0x005FBEE0 clears +0x74 and +0x78 on the position match");
    Check(items[0].field7C == 3, "0x005FBEE0 does not decrement +0x7C when its third argument is zero");
    Check(items[1].field74 == 210 && items[1].field78 == 220 && items[1].field7C == 3,
          "0x005FBEE0 leaves a later duplicate position match untouched");
    Check(externalCalls.size() == 2, "0x005FBEE0 calls one getter and one method on a position match");
    CheckExternalCall(0, kGetter005812D0, &items[0], 0, "0x005FBEE0 calls getter 0x005812D0 first");
    CheckExternalCall(1, kMethod005CA680, &items[0], 0xFFFFFFFFu, "0x005FBEE0 calls method 0x005CA680 second with -1");
    Check(component.fieldF0 == 0, "0x005FBEE0 leaves the first-list count unchanged");
    CheckUntouchedSecondList(component);

    ResetFixture(component, items);
    const std::uint32_t positionUniqueResult = component.MatchPositionGetField0C_005FBEE0(3.0f, 4.0f, 1);
    Check(positionUniqueResult == 300, "0x005FBEE0 returns the unique position match's field at +0x0C");
    Check(items[2].field74 == 0 && items[2].field78 == 0, "0x005FBEE0 clears +0x74 and +0x78 on the unique match");
    Check(items[2].field7C == 2, "0x005FBEE0 decrements +0x7C when its third argument is one");

    ResetFixture(component, items);
    const std::uint32_t positionMissedResult = component.MatchPositionGetField0C_005FBEE0(9.0f, 9.0f, 1);
    Check(positionMissedResult == kNoMatch, "0x005FBEE0 returns -1 when no position matches");
    Check(items[0].field74 == 110 && items[0].field78 == 120 && items[0].field7C == 3, "0x005FBEE0 changes no item on a missed position");
    Check(externalCalls.empty(), "0x005FBEE0 makes no external calls on a missed position");

    return 0;
}