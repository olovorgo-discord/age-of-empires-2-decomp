#ifndef AOE2_PC_AI_STRATEGY_AI_H
#define AOE2_PC_AI_STRATEGY_AI_H

#include "ai_object_identity.h"

namespace aoe2::pc {

// Provisional Strategy AI base component recovered from 0x005F5DF0,
// 0x005F5E20, and 0x005F5E40. The constructor supplies the retail
// "Strategy AI" name and module-type value 0x3F0 to the identity-object
// constructor. It stores its first argument as the base owner identifier and
// passes its second argument to the base constructor's unread fourth argument.
// The larger retail Strategy AI-derived object begins at +0xF0 and is not
// modeled by this component slice.
struct StrategyAIComponent : AIObjectIdentity {
    StrategyAIComponent *Construct005F5DF0(std::uint32_t ownerId, std::uint32_t argument008);
    StrategyAIComponent *DeletingDestroy005F5E20(std::uint32_t deletingFlags);
    void ScalarDestroy005F5E40();
};

static_assert(sizeof(StrategyAIComponent) == sizeof(AIObjectIdentity));

} // namespace aoe2::pc

#endif
