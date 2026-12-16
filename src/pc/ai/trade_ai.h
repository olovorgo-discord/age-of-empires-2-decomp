#ifndef AOE2_PC_AI_TRADE_AI_H
#define AOE2_PC_AI_TRADE_AI_H

#include "ai_object_identity.h"

namespace aoe2::pc {

// Provisional Trade AI base component recovered from 0x005F5B90,
// 0x005F5BD0, 0x005F5BF0, and 0x005F5C20. Both constructors supply the retail
// "Trade AI" name and module-type value 0x3F2 to the identity-object
// constructor and clear the derived component field at +0xF0. The first
// constructor passes its second argument to the base constructor's unread
// fourth argument. The second constructor passes zero there and does not read
// its own second stack argument, although RET 8 preserves the two-argument
// calling convention. The larger retail Trade AI-derived object begins at +0xF4
// and is not modeled by this component slice.
struct TradeAIComponent : AIObjectIdentity {
    std::uint32_t fieldF0;

    TradeAIComponent *Construct005F5B90(std::uint32_t ownerId, std::uint32_t argument008);
    TradeAIComponent *Construct005F5BF0(std::uint32_t ownerId, std::uint32_t unusedArgument008);
    TradeAIComponent *DeletingDestroy005F5BD0(std::uint32_t deletingFlags);
    void ScalarDestroy005F5C20();
};

static_assert(offsetof(TradeAIComponent, fieldF0) == 0x0F0);
static_assert(sizeof(TradeAIComponent) == 0x0F4);

} // namespace aoe2::pc

#endif
