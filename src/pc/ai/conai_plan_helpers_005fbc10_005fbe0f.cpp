// Readable 1.0c image target range
//   0x005FBC10 through 0x005FBE0F
//
// 0x005FBC10 is a three-byte thiscall getter. It returns ConAIComponent
// +0x1F8 and does not modify the component. Its direct caller is 0x0045A4C6.
//
// 0x005FBC20 is a five-argument thiscall helper with RET 0x14 at 0x005FBDFE.
// Its direct callers are 0x0048B7A5 and 0x005FB978. It stores its first two
// signed integers at +0x308 and +0x30C and its three floating-point arguments
// at +0x2FC, +0x300, and +0x304 before validating them. Valid arguments require
// both floats to be strictly positive and both integers to be strictly greater
// than their corresponding float. Invalid arguments call first-list cleanup
// 0x005FC0C0 and return; the two integers and three floats remain stored. The
// two argument-validation floats compare against 0x006355D0.
//
// For every linked first-list item, the helper adds the three stored floats to
// the item fields at +0x50, +0x54, and +0x58. It then removes an item when
// either translated position minus half its size is below zero, or when either
// translated position plus half its size exceeds the corresponding stored
// integer minus one. The half-size multiplier is 0x00635978, the lower-bound
// zero is 0x006355C8, and the four comparisons follow x86 FCOM status
// semantics: equality is retained and unordered comparisons take the removal
// branch. Comparison intermediates use double so signed 32-bit extents are not
// rounded to float before validation or upper-bound comparison.
//
// The traversal is controlled entirely by the +0x6C links from the first inline
// sentinel at +0xF4. The signed count at +0xF0 does not bound the loop. Each
// removal decrements that count, unlinks the item through both +0x6C and +0x70
// links, and invokes the item's first vtable slot with one stack argument and
// flags value one. The count decrement follows the retail 32-bit DEC wrap; an
// INT_MIN count becomes INT_MAX. The helper does not add cycle protection.
//
// The class and positional field names remain observational. This image has no
// usable RTTI or exported C++ symbol for this family.
// Byte-equivalence verification is still pending.

#include "conai.h"

#include <cstring>

namespace aoe2::pc {

namespace {

constexpr double kHalf = 0.5;
constexpr double kZero = 0.0;
constexpr std::uint32_t kDeletingFlagBit = 1U;

using ConAIVirtualDestroy = void(__fastcall *)(ConAIObject *, std::uintptr_t, std::uint32_t);

void DecrementCount(std::int32_t &count) {
    std::uint32_t rawCount = static_cast<std::uint32_t>(count);
    rawCount -= 1U;
    std::memcpy(&count, &rawCount, sizeof(count));
}

void InvokeFirstVirtualDestroy(ConAIObject *object, std::uint32_t flags) {
    void **vtable = static_cast<void **>(object->vtablePointer);
    auto destroy = reinterpret_cast<ConAIVirtualDestroy>(vtable[0]);
    destroy(object, 0, flags);
}

bool IsBelowLowerBound(double value) {
    return !(value >= kZero);
}

bool ExceedsUpperBound(double value, std::int32_t extent) {
    return !(static_cast<double>(extent - 1) >= value);
}

void TranslateItem(ConAIObject &item, float offsetX, float offsetY, float offsetZ) {
    CallConAIObjectSetter005FD840(&item, item.GetField50_005FD7D0() + offsetX);
    CallConAIObjectSetter005FD850(&item, item.GetField54_005FD7E0() + offsetY);
    CallConAIObjectSetter005FD860(&item, item.GetField58_005FD7F0() + offsetZ);
}

bool ShouldRemoveItem(const ConAIObject &item, std::int32_t extentX, std::int32_t extentY) {
    const double halfWidth = item.field5C * kHalf;
    const double halfHeight = item.field60 * kHalf;

    return IsBelowLowerBound(item.field50 - halfWidth) || IsBelowLowerBound(item.field54 - halfHeight) ||
           ExceedsUpperBound(item.field50 + halfWidth, extentX) || ExceedsUpperBound(item.field54 + halfHeight, extentY);
}

} // namespace

char *ConAIComponent::GetText005FBC10() {
    return field1F8;
}

void ConAIComponent::UpdateFirstList005FBC20(std::int32_t newField308, std::int32_t newField30C, float newField2FC, float newField300,
                                             float newField304) {
    field308 = newField308;
    field30C = newField30C;
    field2FC = newField2FC;
    field300 = newField300;
    field304 = newField304;

    if (!(newField2FC > kZero) || !(newField300 > kZero) || !(static_cast<double>(newField308) > newField2FC) ||
        !(static_cast<double>(newField30C) > newField300)) {
        DestroyFirstList005FC0C0();
        return;
    }

    ConAIObject *item = static_cast<ConAIObject *>(fieldF4.field6C);
    while (item != &fieldF4 && item != nullptr) {
        TranslateItem(*item, field2FC, field300, field304);

        if (!ShouldRemoveItem(*item, newField308, newField30C)) {
            item = static_cast<ConAIObject *>(item->field6C);
            continue;
        }

        DecrementCount(fieldF0);
        ConAIObject *previous = static_cast<ConAIObject *>(item->field70);
        ConAIObject *next = static_cast<ConAIObject *>(item->field6C);
        previous->field6C = next;
        next->field70 = previous;
        InvokeFirstVirtualDestroy(item, kDeletingFlagBit);
        item = next;
    }
}

} // namespace aoe2::pc