// Readable 1.0c image target range
//   0x005FBF70 through 0x005FC0BF
//
// 0x005FBF70 and 0x005FBFA0 are parallel vtable methods. Both pass their two
// float coordinates to shared lookup 0x005FBFD0, then apply their signed third
// argument to the matched item's +0x7C field. Positive counts invoke
// 0x005FC2D0 or 0x005FC2E0 once per repetition. Coordinate reads use
// getters 0x005FD7D0 and 0x005FD7E0. Zero and negative counts select
// no repetitions. 0x005FC2E0 independently clamps a negative result to zero.
//
// 0x005FBFD0 searches the first list beginning at component offset +0x160 and
// returns the first item whose +0x50 and +0x54 coordinates both compare equal.
// If the first list misses, it performs the same search on the second list
// beginning at +0x1E4. Either list stops at its inline sentinel or a null link.
//
// 0x005FC070 performs only the second-list search. Neither lookup reads either
// signed list count, modifies a list, or detects cycles.
//
// The class and positional field names remain observational. This image has no
// usable RTTI or exported C++ symbol for this family.
// Byte-equivalence verification is still pending.

#include "conai.h"

namespace aoe2::pc {

namespace {

ConAIObject *NextListItem(ConAIObject *item) {
    return static_cast<ConAIObject *>(item->field6C);
}

} // namespace

void ConAIComponent::MatchPositionIncrementField7C_005FBF70(float x, float y, std::int32_t count) {
    ConAIObject *item = FindPositionFirstOrSecondList_005FBFD0(x, y);

    if (item != nullptr) {
        for (std::int32_t remaining = count; remaining > 0; --remaining) {
            item->IncrementField7C_005FC2D0();
        }
    }
}

void ConAIComponent::MatchPositionDecrementField7C_005FBFA0(float x, float y, std::int32_t count) {
    ConAIObject *item = FindPositionFirstOrSecondList_005FBFD0(x, y);

    if (item != nullptr) {
        for (std::int32_t remaining = count; remaining > 0; --remaining) {
            item->DecrementField7C_005FC2E0();
        }
    }
}

ConAIObject *ConAIComponent::FindPositionFirstOrSecondList_005FBFD0(float x, float y) {
    for (ConAIObject *item = static_cast<ConAIObject *>(fieldF4.field6C); item != &fieldF4 && item != nullptr; item = NextListItem(item)) {
        if (item->GetField50_005FD7D0() == x && item->GetField54_005FD7E0() == y) {
            return item;
        }
    }

    for (ConAIObject *item = static_cast<ConAIObject *>(field178.field6C); item != &field178 && item != nullptr; item = NextListItem(item)) {
        if (item->GetField50_005FD7D0() == x && item->GetField54_005FD7E0() == y) {
            return item;
        }
    }

    return nullptr;
}

ConAIObject *ConAIComponent::FindPositionSecondList_005FC070(float x, float y) {
    for (ConAIObject *item = static_cast<ConAIObject *>(field178.field6C); item != &field178 && item != nullptr; item = NextListItem(item)) {
        if (item->GetField50_005FD7D0() == x && item->GetField54_005FD7E0() == y) {
            return item;
        }
    }

    return nullptr;
}

} // namespace aoe2::pc
