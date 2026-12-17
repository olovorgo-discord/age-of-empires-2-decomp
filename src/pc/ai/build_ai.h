#ifndef AOE2_PC_AI_BUILD_AI_H
#define AOE2_PC_AI_BUILD_AI_H

#include "ai_object_identity.h"
#include "conai.h"

namespace aoe2::pc {

struct BuildAIListComponent : ConAIObject {
    std::uint32_t field80;
    std::uint32_t field84;
    std::uint32_t field88;
    std::uint32_t field8C;
    std::uint32_t field90;
    std::uint32_t field94;
    std::uint32_t field98;
    std::uint32_t field9C;
    std::uint32_t fieldA0;
    std::uint32_t fieldA4;
    std::uint32_t fieldA8;
    std::uint8_t fieldAC;

    BuildAIListComponent *Construct005FD350();
};

static_assert(offsetof(BuildAIListComponent, field80) == 0x080);
static_assert(offsetof(BuildAIListComponent, field84) == 0x084);
static_assert(offsetof(BuildAIListComponent, field88) == 0x088);
static_assert(offsetof(BuildAIListComponent, field8C) == 0x08C);
static_assert(offsetof(BuildAIListComponent, field90) == 0x090);
static_assert(offsetof(BuildAIListComponent, field94) == 0x094);
static_assert(offsetof(BuildAIListComponent, field98) == 0x098);
static_assert(offsetof(BuildAIListComponent, field9C) == 0x09C);
static_assert(offsetof(BuildAIListComponent, fieldA0) == 0x0A0);
static_assert(offsetof(BuildAIListComponent, fieldA4) == 0x0A4);
static_assert(offsetof(BuildAIListComponent, fieldA8) == 0x0A8);
static_assert(offsetof(BuildAIListComponent, fieldAC) == 0x0AC);
static_assert(sizeof(BuildAIListComponent) == 0xB0);

struct BuildAIComponent : AIObjectIdentity {
    BuildAIListComponent fieldF0;
    std::uint32_t field1A0;
    std::uint32_t field1A4;
    char field1A8[4][0x101];
    std::uint32_t field5AC[5];

    BuildAIComponent *Construct005FC310(std::uint32_t ownerId, std::uint32_t argument008);
};

static_assert(offsetof(BuildAIComponent, fieldF0) == 0x0F0);
static_assert(offsetof(BuildAIComponent, field1A0) == 0x1A0);
static_assert(offsetof(BuildAIComponent, field1A4) == 0x1A4);
static_assert(offsetof(BuildAIComponent, field1A8) == 0x1A8);
static_assert(sizeof(BuildAIComponent::field1A8[0]) == 0x101);
static_assert(sizeof(BuildAIComponent::field1A8) == 0x404);
static_assert(offsetof(BuildAIComponent, field5AC) == 0x5AC);
static_assert(sizeof(BuildAIComponent::field5AC) == 0x14);
static_assert(sizeof(BuildAIComponent) == 0x5C0);

} // namespace aoe2::pc

#endif
