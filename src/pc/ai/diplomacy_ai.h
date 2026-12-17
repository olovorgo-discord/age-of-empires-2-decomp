#ifndef AOE2_PC_AI_DIPLOMACY_AI_H
#define AOE2_PC_AI_DIPLOMACY_AI_H

#include "ai_object_identity.h"

extern "C" {

// Observed call signature for 0x00542850. The alternate Diplomacy AI
// constructor calls it thirty times with one unchanged stream descriptor,
// alternating four-byte, four-byte, and one-byte reads.
void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count);

} // extern "C"

namespace aoe2::pc {

// Provisional Diplomacy AI base component recovered from 0x005FA470,
// 0x005FA4E0, 0x005FA500, and 0x005FA5C0. Both constructors supply the retail
// "Diplomacy AI" name and module-type value 0x3EB. The first constructor fills
// the ten +0xF4-series dwords and ten +0x11C-series dwords with 0x31, sets the
// ten +0x144-series bytes to one, and stores -1 at +0x150. The alternate
// constructor consumes ten rounds of four-byte, four-byte, and one-byte
// guarded-read values from one stream descriptor. Any larger retail Diplomacy AI-derived
// fields are not modeled and may begin at or after +0x154.
struct DiplomacyAIComponent : AIObjectIdentity {
    void *fieldF0;
    std::uint32_t fieldF4[10];
    std::uint32_t field11C[10];
    std::uint8_t field144[10];
    std::uint8_t reserved014E[0x150 - 0x14E];
    std::uint32_t field150;

    DiplomacyAIComponent *Construct005FA470(std::uint32_t ownerId, std::uint32_t argument008);
    DiplomacyAIComponent *DeletingDestroy005FA4E0(std::uint32_t deletingFlags);
    DiplomacyAIComponent *Construct005FA500(std::uint32_t ownerId, std::uint32_t streamDescriptor);
    void ScalarDestroy005FA5C0();
};

static_assert(offsetof(DiplomacyAIComponent, fieldF0) == 0x0F0);
static_assert(offsetof(DiplomacyAIComponent, fieldF4) == 0x0F4);
static_assert(sizeof(DiplomacyAIComponent::fieldF4) == 0x28);
static_assert(offsetof(DiplomacyAIComponent, field11C) == 0x11C);
static_assert(sizeof(DiplomacyAIComponent::field11C) == 0x28);
static_assert(offsetof(DiplomacyAIComponent, field144) == 0x144);
static_assert(sizeof(DiplomacyAIComponent::field144) == 0x0A);
static_assert(offsetof(DiplomacyAIComponent, reserved014E) == 0x14E);
static_assert(sizeof(DiplomacyAIComponent::reserved014E) == 0x02);
static_assert(offsetof(DiplomacyAIComponent, field150) == 0x150);
static_assert(sizeof(DiplomacyAIComponent) == 0x154);

} // namespace aoe2::pc

#endif
