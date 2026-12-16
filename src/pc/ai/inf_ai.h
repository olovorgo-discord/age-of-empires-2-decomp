#ifndef AOE2_PC_AI_INF_AI_H
#define AOE2_PC_AI_INF_AI_H

#include "ai_object_identity.h"

namespace aoe2::pc {

// Provisional InfAI base component recovered from 0x005F6FA0, 0x005F6FD0,
// and 0x005F6FF0. The constructor supplies the retail "InfAI" name and
// module-type value 0x3ED to the identity-object constructor. It stores its
// first argument as the base owner identifier and passes its second argument to
// the base constructor's unread fourth argument.
// The larger retail InfAI-derived object begins at +0xF0 and is not modeled by this component slice.
struct InfAIComponent : AIObjectIdentity {
    InfAIComponent *Construct005F6FA0(std::uint32_t ownerId, std::uint32_t argument008);
    InfAIComponent *DeletingDestroy005F6FD0(std::uint32_t deletingFlags);
    void ScalarDestroy005F6FF0();
};

static_assert(sizeof(InfAIComponent) == sizeof(AIObjectIdentity));

} // namespace aoe2::pc

#endif
