// Readable 1.0c image target range
//   0x005FBE10 through 0x005FBF6F
//
// 0x005FBE10 is a two-argument thiscall method. It walks the first list from
// the sentinel's +0x6C link and stops at the first item whose +0x50 and +0x54
// fields match the corresponding fields in its query object, as determined by
// 0x005FC270. It stores its second argument in the matched item's +0x78 field
// through 0x005FC2C0 and returns without examining later duplicates. A missed
// query changes no item.
//
// 0x005FBE60 uses the same query-object match rule. On the first match it
// clears +0x74 through 0x005FC2B0 and +0x78 through 0x005FC2C0, reads +0x0C
// through getter 0x005812D0, passes -1 to
// method 0x005CA680, conditionally decrements +0x7C when its second argument is
// one, and returns the read +0x0C value. A missed query returns -1.
//
// 0x005FBEE0 behaves like 0x005FBE60, including the 0x005FC2B0,
// 0x005FC2C0, 0x005812D0, 0x005CA680, and 0x005FC2E0 call sequence, but
// compares each item's +0x50 and +0x54 fields through getters 0x005FD7D0 and
// 0x005FD7E0 against its first two float arguments. It takes three stack
// arguments and returns -1 when no item matches.
//
// All three methods walk only the first list. The signed count at +0xF0 is
// neither read nor changed, and the second list remains untouched. Traversal
// stops at the first-list sentinel or a null link and does not detect cycles.
//
// The method and positional field names remain observational. This image has no
// usable RTTI or exported C++ symbol for this family.
// Byte-equivalence verification is still pending.

#include "conai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kNoMatch = 0xFFFFFFFFu;
constexpr std::uint32_t kMethodArgument = 0xFFFFFFFFu;
constexpr std::uint32_t kDecrementFlag = 1U;
constexpr std::uint32_t kClearField = 0;

ConAIObject *NextFirstListItem(ConAIObject *item) {
    return static_cast<ConAIObject *>(item->field6C);
}

std::uint32_t FinishMatch(ConAIObject *item, std::uint32_t flag) {
    item->SetField74_005FC2B0(kClearField);
    item->SetField78_005FC2C0(kClearField);

    const std::uint32_t result = CallConAIObjectGetter005812D0(item);
    CallConAIObjectMethod_005CA680(item, kMethodArgument);

    if (flag == kDecrementFlag) {
        item->DecrementField7C_005FC2E0();
    }

    return result;
}

} // namespace

void ConAIComponent::MatchQuerySetField78_005FBE10(const ConAIObject *query, std::uint32_t value) {
    for (ConAIObject *item = static_cast<ConAIObject *>(fieldF4.field6C); item != &fieldF4 && item != nullptr; item = NextFirstListItem(item)) {
        if (ConAIObject::AreFieldsEqual005FC270(*item, *query)) {
            item->SetField78_005FC2C0(value);
            return;
        }
    }
}

std::uint32_t ConAIComponent::MatchQueryGetField0C_005FBE60(const ConAIObject *query, std::uint32_t flag) {
    for (ConAIObject *item = static_cast<ConAIObject *>(fieldF4.field6C); item != &fieldF4 && item != nullptr; item = NextFirstListItem(item)) {
        if (ConAIObject::AreFieldsEqual005FC270(*item, *query)) {
            return FinishMatch(item, flag);
        }
    }

    return kNoMatch;
}

std::uint32_t ConAIComponent::MatchPositionGetField0C_005FBEE0(float x, float y, std::uint32_t flag) {
    for (ConAIObject *item = static_cast<ConAIObject *>(fieldF4.field6C); item != &fieldF4 && item != nullptr; item = NextFirstListItem(item)) {
        if (item->GetField50_005FD7D0() == x && item->GetField54_005FD7E0() == y) {
            return FinishMatch(item, flag);
        }
    }

    return kNoMatch;
}

} // namespace aoe2::pc