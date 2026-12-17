#ifndef AOE2_PC_AI_EMOTIONAL_AI_H
#define AOE2_PC_AI_EMOTIONAL_AI_H

#include "ai_object_identity.h"

extern "C" {

// Observed call signature for 0x00542850. The alternate Emotional AI
// constructor calls it six times with one unchanged stream descriptor,
// successive destination addresses, and a four-byte count.
void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count);

} // extern "C"

namespace aoe2::pc {

// Provisional Emotional AI base component recovered from 0x005F9FB0,
// 0x005FA0F0, 0x005FA110, and 0x005FA280. Both constructors supply the retail
// "Emotional AI" name and module-type value 0x3EC. The first constructor fills
// the six +0xF4-series dwords with 0x31. The alternate constructor passes the
// same second-argument stream descriptor to all six helper calls. Both copy six retail
// stance strings into 30-byte regions beginning at +0x10C. Any larger retail Emotional AI-derived
// fields are not modeled and may begin at or after +0x1C0.
struct EmotionalAIComponent : AIObjectIdentity {
    void *fieldF0;
    std::uint32_t fieldF4[6];
    char field10C[6][0x1E];

    EmotionalAIComponent *Construct005F9FB0(std::uint32_t ownerId, std::uint32_t argument008);
    EmotionalAIComponent *DeletingDestroy005FA0F0(std::uint32_t deletingFlags);
    EmotionalAIComponent *Construct005FA110(std::uint32_t ownerId, std::uint32_t fieldF4StreamDescriptor);
    void ScalarDestroy005FA280();
};

static_assert(offsetof(EmotionalAIComponent, fieldF0) == 0x0F0);
static_assert(offsetof(EmotionalAIComponent, fieldF4) == 0x0F4);
static_assert(sizeof(EmotionalAIComponent::fieldF4) == 0x18);
static_assert(offsetof(EmotionalAIComponent, field10C) == 0x10C);
static_assert(sizeof(EmotionalAIComponent::field10C) == 0xB4);
static_assert(sizeof(EmotionalAIComponent) == 0x1C0);

} // namespace aoe2::pc

#endif
