// Native behavior coverage for 0x005FBC10 through 0x005FBE0F.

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
constexpr std::uint32_t kDeleteFlags = 1;

struct DestroyCall {
    ConAIObject *object;
    std::uint32_t flags;
};

struct SetterCall {
    std::uint32_t method;
    ConAIObject *object;
    float value;
};

std::vector<DestroyCall> destroyCalls;
std::vector<SetterCall> setterCalls;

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

void LinkFirstList(ConAIComponent &component, ConAIObject *items, std::size_t itemCount) {
    ConAIObject &sentinel = component.fieldF4;
    sentinel.field6C = itemCount == 0 ? &sentinel : &items[0];
    sentinel.field70 = itemCount == 0 ? &sentinel : &items[itemCount - 1];

    for (std::size_t index = 0; index < itemCount; ++index) {
        items[index].field6C = index + 1 == itemCount ? &sentinel : &items[index + 1];
        items[index].field70 = index == 0 ? &sentinel : &items[index - 1];
    }
}

void InitializeItem(ConAIObject &item, float x, float y, float z, float width, float height) {
    Seed(item);
    item.field50 = x;
    item.field54 = y;
    item.field58 = z;
    item.field5C = width;
    item.field60 = height;
}

void CheckStoredInputs(const ConAIComponent &component, std::int32_t field308, std::int32_t field30C, float field2FC, float field300,
                       float field304) {
    Check(component.field308 == field308, "0x005FBC20 stores its first signed integer at +0x308");
    Check(component.field30C == field30C, "0x005FBC20 stores its second signed integer at +0x30C");
    Check(component.field2FC == field2FC, "0x005FBC20 stores its first float at +0x2FC");
    Check(component.field300 == field300, "0x005FBC20 stores its second float at +0x300");
    Check(component.field304 == field304, "0x005FBC20 stores its third float at +0x304");
}

void CheckTranslation(const ConAIObject &item, float x, float y, float z, const char *what) {
    Check(item.field50 == x && item.field54 == y && item.field58 == z, what);
}

void CheckCleanupAfterInvalid(ConAIComponent &component, ConAIObject &item) {
    Check(destroyCalls.size() == 1, "an invalid 0x005FBC20 argument clears the first list");
    if (!destroyCalls.empty()) {
        Check(destroyCalls[0].object == &item, "first-list cleanup visits the linked item");
        Check(destroyCalls[0].flags == kDeleteFlags, "first-list cleanup passes flags value one");
    }
    Check(setterCalls.empty(), "invalid 0x005FBC20 arguments do not update any item");
    Check(component.fieldF0 == 0, "first-list cleanup clears the signed count");
    Check(component.fieldF4.field6C == &component.fieldF4 && component.fieldF4.field70 == &component.fieldF4,
          "first-list cleanup resets both sentinel links");
    Check(item.field50 == 11.0f && item.field54 == 12.0f && item.field58 == 13.0f,
          "invalid 0x005FBC20 arguments leave item translation fields unchanged");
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

void CallConAIObjectSetter005FD840(ConAIObject *object, float value) {
    setterCalls.push_back({0x005FD840, object, value});
    object->field50 = value;
}

void CallConAIObjectSetter005FD850(ConAIObject *object, float value) {
    setterCalls.push_back({0x005FD850, object, value});
    object->field54 = value;
}

void CallConAIObjectSetter005FD860(ConAIObject *object, float value) {
    setterCalls.push_back({0x005FD860, object, value});
    object->field58 = value;
}

} // extern "C"

namespace {

void __fastcall RecordDestroy(ConAIObject *object, std::uintptr_t, std::uint32_t flags) {
    destroyCalls.push_back({object, flags});
}

} // namespace

int main() {
    static_assert(sizeof(ConAIComponent) == 0x314);
    static_assert(offsetof(ConAIComponent, fieldF0) == 0x0F0);
    static_assert(offsetof(ConAIComponent, field1F8) == 0x1F8);

    ConAIComponent component{};
    Seed(component);
    std::strcpy(component.field1F8, "Plan-A");
    const ConAIComponent beforeGetter = component;
    char *text = component.GetText005FBC10();
    Check(text == component.field1F8, "0x005FBC10 returns the component text pointer at +0x1F8");
    Check(std::memcmp(&component, &beforeGetter, sizeof(component)) == 0, "0x005FBC10 does not mutate the component");

    ConAIObject items[8];
    void *fakeVtable[1] = {reinterpret_cast<void *>(&RecordDestroy)};
    InitializeItem(items[0], 20.0f, 15.0f, 0.0f, 10.0f, 10.0f);
    InitializeItem(items[1], -10.0f, 15.0f, 0.0f, 10.0f, 10.0f);
    InitializeItem(items[2], -5.0f, 15.0f, 0.0f, 10.0f, 10.0f);
    InitializeItem(items[3], 20.0f, -15.0f, 0.0f, 10.0f, 10.0f);
    InitializeItem(items[4], 84.0f, 15.0f, 0.0f, 10.0f, 10.0f);
    InitializeItem(items[5], 20.0f, 54.0f, 0.0f, 10.0f, 10.0f);
    InitializeItem(items[6], 80.0f, 60.0f, 0.0f, 10.0f, 10.0f);
    InitializeItem(items[7], 85.0f, 20.0f, 0.0f, 10.0f, 10.0f);
    for (ConAIObject &item : items) {
        item.vtablePointer = fakeVtable;
    }
    component.fieldF0 = 9;
    component.field174 = 0x12345678;
    component.field178.field6C = reinterpret_cast<void *>(0x11111111u);
    component.field178.field70 = reinterpret_cast<void *>(0x22222222u);
    LinkFirstList(component, items, 8);

    component.UpdateFirstList005FBC20(100, 80, 10.0f, 20.0f, 30.0f);
    CheckStoredInputs(component, 100, 80, 10.0f, 20.0f, 30.0f);

    CheckTranslation(items[0], 30.0f, 35.0f, 30.0f, "0x005FBC20 translates the safe item by all three deltas");
    CheckTranslation(items[1], 0.0f, 35.0f, 30.0f, "0x005FBC20 translates the lower-bound-failure item before removing it");
    CheckTranslation(items[2], 5.0f, 35.0f, 30.0f, "0x005FBC20 retains an item whose translated X is exactly half its width");
    CheckTranslation(items[3], 30.0f, 5.0f, 30.0f, "0x005FBC20 retains an item whose translated Y is exactly half its height");
    CheckTranslation(items[4], 94.0f, 35.0f, 30.0f, "0x005FBC20 retains an item whose translated right edge equals extent X minus one");
    CheckTranslation(items[5], 30.0f, 74.0f, 30.0f, "0x005FBC20 retains an item whose translated lower edge equals extent Y minus one");
    CheckTranslation(items[6], 90.0f, 80.0f, 30.0f, "0x005FBC20 translates the height-overflow item before removing it");
    CheckTranslation(items[7], 95.0f, 40.0f, 30.0f, "0x005FBC20 translates the width-overflow item before removing it");

    Check(destroyCalls.size() == 3, "0x005FBC20 removes exactly the three out-of-bounds items");
    if (destroyCalls.size() == 3) {
        Check(destroyCalls[0].object == &items[1] && destroyCalls[0].flags == kDeleteFlags,
              "0x005FBC20 deletes the lower-bound-failure item first with flags value one");
        Check(destroyCalls[1].object == &items[6] && destroyCalls[1].flags == kDeleteFlags,
              "0x005FBC20 deletes the height-overflow item second with flags value one");
        Check(destroyCalls[2].object == &items[7] && destroyCalls[2].flags == kDeleteFlags,
              "0x005FBC20 deletes the width-overflow item third with flags value one");
    }

    Check(component.fieldF0 == 6, "0x005FBC20 decrements the count once per removed item");
    Check(component.fieldF4.field6C == &items[0] && component.fieldF4.field70 == &items[5],
          "0x005FBC20 repairs both sentinel links after removing three items");
    Check(items[0].field6C == &items[2] && items[0].field70 == &component.fieldF4 && items[2].field6C == &items[3] && items[2].field70 == &items[0] &&
              items[3].field6C == &items[4] && items[3].field70 == &items[2] && items[4].field6C == &items[5] && items[4].field70 == &items[3] &&
              items[5].field6C == &component.fieldF4 && items[5].field70 == &items[4],
          "0x005FBC20 leaves the five retained items in one bidirectional ring");
    Check(component.field174 == 0x12345678 && component.field178.field6C == reinterpret_cast<void *>(0x11111111u) &&
              component.field178.field70 == reinterpret_cast<void *>(0x22222222u),
          "0x005FBC20 leaves the second list and its count unchanged");

    Check(setterCalls.size() == 24, "0x005FBC20 calls all three external setters once for every visited item");
    const std::uint32_t expectedSetterMethods[] = {0x005FD840, 0x005FD850, 0x005FD860};
    for (std::size_t itemIndex = 0; itemIndex < 8; ++itemIndex) {
        for (std::size_t callIndex = 0; callIndex < 3; ++callIndex) {
            const std::size_t index = itemIndex * 3 + callIndex;
            if (index >= setterCalls.size()) {
                continue;
            }
            Check(setterCalls[index].method == expectedSetterMethods[callIndex], "0x005FBC20 preserves setter order");
            Check(setterCalls[index].object == &items[itemIndex], "0x005FBC20 passes the current item to each setter");
        }
    }

    destroyCalls.clear();
    setterCalls.clear();
    component = ConAIComponent{};
    Seed(component);
    ConAIObject invalidItem;
    Seed(invalidItem);
    invalidItem.field50 = 11.0f;
    invalidItem.field54 = 12.0f;
    invalidItem.field58 = 13.0f;
    invalidItem.vtablePointer = fakeVtable;
    component.fieldF0 = 1;
    component.field174 = 0x12345678;
    LinkFirstList(component, &invalidItem, 1);
    component.UpdateFirstList005FBC20(10, 20, 0.0f, 1.0f, 2.0f);
    CheckStoredInputs(component, 10, 20, 0.0f, 1.0f, 2.0f);
    CheckCleanupAfterInvalid(component, invalidItem);
    Check(component.field174 == 0x12345678, "invalid arguments leave the second-list count unchanged");

    constexpr float kInvalidCaseFloats[] = {0.0f, 1.0f, 10.0f, 20.0f};
    const std::int32_t invalidCases[][5] = {
        {10, 20, 0, 1, 2},
        {10, 20, 1, 0, 2},
        {10, 20, 2, 1, 2},
        {10, 20, 1, 3, 2},
    };
    for (std::size_t caseIndex = 0; caseIndex < 4; ++caseIndex) {
        const auto &testCase = invalidCases[caseIndex];
        destroyCalls.clear();
        setterCalls.clear();
        component = ConAIComponent{};
        Seed(component);
        Seed(invalidItem);
        invalidItem.field50 = 11.0f;
        invalidItem.field54 = 12.0f;
        invalidItem.field58 = 13.0f;
        invalidItem.vtablePointer = fakeVtable;
        component.fieldF0 = 1;
        LinkFirstList(component, &invalidItem, 1);
        const float field2FC = kInvalidCaseFloats[testCase[2]];
        const float field300 = kInvalidCaseFloats[testCase[3]];
        const float field304 = kInvalidCaseFloats[testCase[4]];
        component.UpdateFirstList005FBC20(testCase[0], testCase[1], field2FC, field300, field304);
        CheckStoredInputs(component, testCase[0], testCase[1], field2FC, field300, field304);
        CheckCleanupAfterInvalid(component, invalidItem);
    }

    ConAIObject wrapCountItem;
    destroyCalls.clear();
    setterCalls.clear();
    component = ConAIComponent{};
    Seed(component);
    InitializeItem(wrapCountItem, -20.0f, 15.0f, 0.0f, 10.0f, 10.0f);
    wrapCountItem.vtablePointer = fakeVtable;
    component.fieldF0 = -2147483647 - 1;
    LinkFirstList(component, &wrapCountItem, 1);
    component.UpdateFirstList005FBC20(100, 80, 10.0f, 20.0f, 30.0f);
    Check(destroyCalls.size() == 1, "0x005FBC20 removes the lower-bound item from an INT_MIN count");
    Check(component.fieldF0 == 2147483647, "0x005FBC20 wraps an INT_MIN count to INT_MAX on removal");

    ConAIObject precisionItem;
    destroyCalls.clear();
    setterCalls.clear();
    component = ConAIComponent{};
    Seed(component);
    InitializeItem(precisionItem, 0.0f, 0.0f, 0.0f, 1.0f, 10.0f);
    precisionItem.vtablePointer = fakeVtable;
    component.fieldF0 = 1;
    LinkFirstList(component, &precisionItem, 1);
    component.UpdateFirstList005FBC20(16777217, 80, 16777216.0f, 1.0f, 2.0f);
    CheckStoredInputs(component, 16777217, 80, 16777216.0f, 1.0f, 2.0f);
    Check(setterCalls.size() == 3, "0x005FBC20 compares the signed 32-bit extent before rounding it to float");
    Check(destroyCalls.size() == 1, "0x005FBC20 removes the large-extent item after translating it");

    destroyCalls.clear();
    setterCalls.clear();
    component = ConAIComponent{};
    Seed(component);
    InitializeItem(precisionItem, 16777219.0f, 10.0f, 0.0f, 1.0f, 10.0f);
    precisionItem.vtablePointer = fakeVtable;
    component.fieldF0 = 1;
    LinkFirstList(component, &precisionItem, 1);
    component.UpdateFirstList005FBC20(16777220, 80, 0.5f, 1.0f, 2.0f);
    CheckStoredInputs(component, 16777220, 80, 0.5f, 1.0f, 2.0f);
    Check(setterCalls.size() == 3, "0x005FBC20 translates the precision-boundary item before its bounds test");
    Check(destroyCalls.size() == 1, "0x005FBC20 compares the upper bound against the exact signed extent minus one");

    return 0;
}
