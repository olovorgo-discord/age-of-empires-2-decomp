#ifndef AOE2_PC_AI_TACTICAL_AI_H
#define AOE2_PC_AI_TACTICAL_AI_H

#include "ai_object_identity.h"

namespace aoe2::pc {

// Provisional Tactical AI base component recovered from 0x005F5D90,
// 0x005F5DC0, and 0x005F5DE0. The constructor supplies the retail
// "TacAI" name and module-type value 0x3F1 to the identity-object
// constructor. It stores its first argument as the base owner identifier and
// passes its second argument to the base constructor's unread fourth argument.
// The larger retail Tactical AI-derived object begins at +0xF0 and is not
// modeled by this component slice.
struct TacticalAIComponent : AIObjectIdentity {
    TacticalAIComponent *Construct005F5D90(std::uint32_t ownerId, std::uint32_t argument008);
    TacticalAIComponent *DeletingDestroy005F5DC0(std::uint32_t deletingFlags);
    void ScalarDestroy005F5DE0();
};

static_assert(sizeof(TacticalAIComponent) == sizeof(AIObjectIdentity));

} // namespace aoe2::pc

#endif
