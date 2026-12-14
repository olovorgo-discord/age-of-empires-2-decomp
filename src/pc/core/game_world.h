#ifndef AOE2_PC_GAME_WORLD_H
#define AOE2_PC_GAME_WORLD_H

#include "../render/render.h"

#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

// Layout recovered from 0x0043E320 and 0x0043E370. Modes 4, 5, and 6
// dereference the object at +0x1820 and read the paired pointers at +0x1070
// and +0x1074. Mode 7 resolves an object through the shared-base registry and
// reads the corresponding fields at +0x90C and +0x910. Higher-level names are
// still unknown, so these fields remain positional.
struct GameWorldReferenceObject {
    std::uint8_t padding000[0x1070];
    void *field1070;
    void *field1074;
};

static_assert(offsetof(GameWorldReferenceObject, field1070) == 0x1070);
static_assert(offsetof(GameWorldReferenceObject, field1074) == 0x1074);
static_assert(sizeof(GameWorldReferenceObject) == 0x1078);

struct GameWorldNamedScreenObject {
    SharedBaseObject sharedBase;
    std::uint8_t padding0f8[0x90c - sizeof(SharedBaseObject)];
    void *field90c;
    void *field910;
};

static_assert(offsetof(GameWorldNamedScreenObject, sharedBase) == 0x0000);
static_assert(offsetof(GameWorldNamedScreenObject, field90c) == 0x090C);
static_assert(offsetof(GameWorldNamedScreenObject, field910) == 0x0910);
static_assert(sizeof(GameWorldNamedScreenObject) == 0x0914);

struct GameWorld {
    std::uint8_t padding000[0x1e0];
    std::uint32_t mode1e0;
    std::uint8_t padding1e4[0x1820 - 0x1e4];

    GameWorldReferenceObject *reference1820;
    std::uint8_t padding1824[0x1b34 - 0x1824];
    std::uint8_t subStructure1b34[0x20];

    void *Accessor0043E320();
    void *Accessor0043E370();
    std::uint8_t *SubObject0043E3C0();
};

static_assert(offsetof(GameWorld, mode1e0) == 0x1e0);
static_assert(offsetof(GameWorld, reference1820) == 0x1820);
static_assert(offsetof(GameWorld, subStructure1b34) == 0x1b34);

} // namespace aoe2::pc

#endif
