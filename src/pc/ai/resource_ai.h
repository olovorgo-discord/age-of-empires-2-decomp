#ifndef AOE2_PC_AI_RESOURCE_AI_H
#define AOE2_PC_AI_RESOURCE_AI_H

#include "ai_object_identity.h"

extern "C" {

// Observed call signature for 0x00542850. The first argument is a stream
// descriptor, the second is a destination address, and the third is a byte
// count. The helper's guarded-read internals are not reconstructed here.
void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count);

} // extern "C"

namespace aoe2::pc {

// Provisional Resource AI base component recovered from 0x0048A030, 0x0048A070,
// 0x0048A090, and 0x0048A110. The first constructor uses the retail
// "Resource AI" name. The second uses the retail "ResAI" abbreviation. Both
// construct the common identity base with module type 0x3EF. The observed fields
// begin at +0xF0 and +0xF4. Any larger retail Resource AI-derived fields are not modeled and may begin at or after +0xF8.
// Higher-level meanings remain pending.
struct ResourceAIComponent : AIObjectIdentity {
    void *fieldF0;
    std::uint32_t fieldF4;

    ResourceAIComponent *Construct0048A030(std::uint32_t ownerId, std::uint32_t fieldF4Value, std::uint32_t unreadArgument00C,
                                           std::uint32_t unreadArgument010, std::uint32_t unreadArgument014, std::uint32_t unreadArgument018);
    ResourceAIComponent *DeletingDestroy0048A070(std::uint32_t deletingFlags);
    ResourceAIComponent *Construct0048A090(std::uint32_t ownerId, std::uint32_t fieldF4StreamDescriptor);
    void ScalarDestroy0048A110();
};

static_assert(offsetof(ResourceAIComponent, fieldF0) == 0x0F0);
static_assert(offsetof(ResourceAIComponent, fieldF4) == 0x0F4);
static_assert(sizeof(ResourceAIComponent) == 0x0F8);

} // namespace aoe2::pc

#endif
