// Native behavior coverage for 0x005FBF70 through 0x005FC0BF.

#include "conai.h"

#include <algorithm>
#include <cstdint>
#include <iostream>

using aoe2::pc::ConAIComponent;
using aoe2::pc::ConAIObject;

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kSeed = 0xA5;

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

void InitializeItem(ConAIObject &item, float x, float y, std::uint32_t field7C) {
    Seed(item);
    item.field50 = x;
    item.field54 = y;
    item.field7C = field7C;
}

void LinkList(ConAIObject &sentinel, ConAIObject *items, std::size_t itemCount) {
    sentinel.field6C = itemCount == 0 ? &sentinel : &items[0];
    sentinel.field70 = itemCount == 0 ? &sentinel : &items[itemCount - 1];

    for (std::size_t index = 0; index < itemCount; ++index) {
        items[index].field6C = index + 1 == itemCount ? &sentinel : &items[index + 1];
        items[index].field70 = index == 0 ? &sentinel : &items[index - 1];
    }
}

void ResetFixture(ConAIComponent &component, ConAIObject (&firstItems)[2], ConAIObject (&secondItems)[2]) {
    component = ConAIComponent{};
    Seed(component);
    InitializeItem(firstItems[0], 1.0f, 2.0f, 3);
    InitializeItem(firstItems[1], 5.0f, 6.0f, 20);
    InitializeItem(secondItems[0], 1.0f, 2.0f, 1);
    InitializeItem(secondItems[1], 5.0f, 6.0f, 30);
    component.fieldF0 = -11;
    component.field174 = 13;
    LinkList(component.fieldF4, firstItems, 2);
    LinkList(component.field178, secondItems, 2);
}

void CheckCounts(const ConAIComponent &component) {
    Check(component.fieldF0 == -11, "position lookups leave the first-list count unchanged");
    Check(component.field174 == 13, "position lookups leave the second-list count unchanged");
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

} // extern "C"

int main() {
    static_assert(sizeof(ConAIComponent) == 0x314);
    static_assert(offsetof(ConAIComponent, fieldF0) == 0x0F0);
    static_assert(offsetof(ConAIComponent, field174) == 0x174);

    ConAIComponent component{};
    ConAIObject firstItems[2];
    ConAIObject secondItems[2];

    ResetFixture(component, firstItems, secondItems);
    Check(component.FindPositionFirstOrSecondList_005FBFD0(1.0f, 2.0f) == &firstItems[0],
          "0x005FBFD0 prefers the first-list position match over a later second-list duplicate");
    Check(component.FindPositionFirstOrSecondList_005FBFD0(5.0f, 6.0f) == &firstItems[1], "0x005FBFD0 finds the second item in the first list");
    Check(component.FindPositionFirstOrSecondList_005FBFD0(9.0f, 9.0f) == nullptr, "0x005FBFD0 returns null when both lists miss the position");
    Check(component.FindPositionSecondList_005FC070(1.0f, 2.0f) == &secondItems[0], "0x005FC070 finds the first second-list match");
    Check(component.FindPositionSecondList_005FC070(5.0f, 6.0f) == &secondItems[1], "0x005FC070 finds a later second-list match");
    Check(component.FindPositionSecondList_005FC070(9.0f, 9.0f) == nullptr, "0x005FC070 returns null when the second list misses");
    Check(component.FindPositionSecondList_005FC070(1.0f, 2.0f) != &firstItems[0], "0x005FC070 does not consult the first list");
    CheckCounts(component);

    ResetFixture(component, firstItems, secondItems);
    component.MatchPositionIncrementField7C_005FBF70(1.0f, 2.0f, 3);
    Check(firstItems[0].field7C == 6, "0x005FBF70 increments the first-list match's field at +0x7C three times");
    Check(secondItems[0].field7C == 1, "0x005FBF70 leaves a later second-list duplicate unchanged");
    Check(firstItems[1].field7C == 20 && secondItems[1].field7C == 30, "0x005FBF70 leaves non-matching items unchanged");
    CheckCounts(component);

    ResetFixture(component, firstItems, secondItems);
    component.MatchPositionDecrementField7C_005FBFA0(1.0f, 2.0f, 2);
    Check(firstItems[0].field7C == 1, "0x005FBFA0 decrements the first-list match's field at +0x7C twice");
    Check(secondItems[0].field7C == 1, "0x005FBFA0 leaves a later second-list duplicate unchanged");
    Check(firstItems[1].field7C == 20 && secondItems[1].field7C == 30, "0x005FBFA0 leaves non-matching items unchanged");
    CheckCounts(component);

    ResetFixture(component, firstItems, secondItems);
    component.MatchPositionIncrementField7C_005FBF70(5.0f, 2.0f, 4);
    Check(firstItems[0].field7C == 3 && firstItems[1].field7C == 20, "0x005FBF70 ignores a first-item-only X-coordinate match");
    component.MatchPositionIncrementField7C_005FBF70(1.0f, 9.0f, 4);
    Check(firstItems[0].field7C == 3, "0x005FBF70 ignores a first-item-only Y-coordinate match");
    component.MatchPositionDecrementField7C_005FBFA0(1.0f, 9.0f, 4);
    Check(firstItems[0].field7C == 3, "0x005FBFA0 ignores partial-coordinate matches");

    ResetFixture(component, firstItems, secondItems);
    component.MatchPositionIncrementField7C_005FBF70(5.0f, 6.0f, 2);
    Check(firstItems[1].field7C == 22, "0x005FBF70 increments the later first-list match");
    component.MatchPositionDecrementField7C_005FBFA0(5.0f, 6.0f, 0);
    Check(firstItems[1].field7C == 22, "0x005FBFA0 makes no decrement when its count is zero");
    component.MatchPositionIncrementField7C_005FBF70(5.0f, 6.0f, -2);
    Check(firstItems[1].field7C == 22, "0x005FBF70 makes no increment when its count is negative");
    component.MatchPositionDecrementField7C_005FBFA0(5.0f, 6.0f, -3);
    Check(firstItems[1].field7C == 22, "0x005FBFA0 makes no decrement when its count is negative");

    component.MatchPositionIncrementField7C_005FBF70(9.0f, 10.0f, 2);
    component.MatchPositionDecrementField7C_005FBFA0(9.0f, 10.0f, 2);
    Check(firstItems[0].field7C == 3 && firstItems[1].field7C == 22 && secondItems[0].field7C == 1 && secondItems[1].field7C == 30,
          "positive-count wrappers make no mutation after both lists miss");
    Check(component.FindPositionFirstOrSecondList_005FBFD0(9.0f, 10.0f) == nullptr, "the missed-wrapper fixture has no item in either list");

    ResetFixture(component, firstItems, secondItems);
    firstItems[0].field50 = 7.0f;
    firstItems[0].field54 = 8.0f;
    component.MatchPositionIncrementField7C_005FBF70(1.0f, 2.0f, 2);
    Check(secondItems[0].field7C == 3, "0x005FBF70 falls back to a second-list match after the first list misses");
    Check(firstItems[0].field7C == 3 && firstItems[1].field7C == 20, "0x005FBF70 leaves all first-list items unchanged after a fallback");
    component.MatchPositionDecrementField7C_005FBFA0(1.0f, 2.0f, 4);
    Check(secondItems[0].field7C == 0, "0x005FBFA0 clamps the decrement of +0x7C at zero");
    Check(secondItems[1].field7C == 30, "0x005FBFA0 leaves a later second-list item unchanged");
    CheckCounts(component);

    component = ConAIComponent{};
    Seed(component);
    ConAIObject nullSentinelItem;
    InitializeItem(nullSentinelItem, 1.0f, 2.0f, 3);
    component.fieldF4.field6C = nullptr;
    component.fieldF4.field70 = &component.fieldF4;
    component.field178.field6C = &nullSentinelItem;
    component.field178.field70 = &component.field178;
    nullSentinelItem.field6C = nullptr;
    nullSentinelItem.field70 = &component.field178;
    Check(component.FindPositionFirstOrSecondList_005FBFD0(1.0f, 2.0f) == &nullSentinelItem,
          "0x005FBFD0 skips a null first-list head and reaches the second list");
    Check(component.FindPositionSecondList_005FC070(1.0f, 2.0f) == &nullSentinelItem,
          "0x005FC070 accepts a second-list item terminated by a null link");
    Check(component.FindPositionFirstOrSecondList_005FBFD0(3.0f, 4.0f) == nullptr, "0x005FBFD0 returns null after a null-chain miss");
    Check(component.FindPositionSecondList_005FC070(3.0f, 4.0f) == nullptr, "0x005FC070 returns null after a null-chain miss");

    component = ConAIComponent{};
    Seed(component);
    component.fieldF4.field6C = &component.fieldF4;
    component.fieldF4.field70 = &component.fieldF4;
    component.field178.field6C = &component.field178;
    component.field178.field70 = &component.field178;
    Check(component.FindPositionFirstOrSecondList_005FBFD0(1.0f, 2.0f) == nullptr, "0x005FBFD0 handles empty self-linked sentinels");
    Check(component.FindPositionSecondList_005FC070(1.0f, 2.0f) == nullptr, "0x005FC070 handles an empty self-linked sentinel");

    return 0;
}
