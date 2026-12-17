#ifndef AOE2_PC_UI_ONE_BUTTON_TECH_TREE_H
#define AOE2_PC_UI_ONE_BUTTON_TECH_TREE_H

#include "../render/render.h"

#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

// Screen object passed to the command dispatcher at 0x005AF0C0. It shares the
// reconstructed SharedBaseObject prefix and adds no data members. Vtable slot
// +0x64 takes command and argument values and returns an int.
struct OneButtonTechTreeScreenObject : SharedBaseObject {
    std::int32_t CommandCallback(std::uint32_t command, std::uint32_t argument) const;
};

static_assert(sizeof(OneButtonTechTreeScreenObject) == sizeof(SharedBaseObject));

// Entry layout verified by the catalog search at 0x0058F550. The first field
// is compared as a dword and the following three fields are compared as bytes.
struct TechnologyTreeEntry {
    std::int32_t match000;
    std::uint8_t padding004[0x08 - 0x04];
    std::uint8_t match008;
    std::uint8_t match009;
    std::uint8_t match00A;
    std::uint8_t padding00B;
};

static_assert(offsetof(TechnologyTreeEntry, match000) == 0x00);
static_assert(offsetof(TechnologyTreeEntry, match008) == 0x08);
static_assert(offsetof(TechnologyTreeEntry, match009) == 0x09);
static_assert(offsetof(TechnologyTreeEntry, match00A) == 0x0A);
static_assert(sizeof(TechnologyTreeEntry) == 0x0C);

// Catalog layout verified by 0x0058F550. The dword at +0x08 bounds the group
// index. +0x0C is an array of group entry-array pointers, and +0x10 is an
// array of signed group entry counts.
struct TechnologyTreeCatalog {
    std::uint8_t padding000[0x08];
    std::int32_t groupCount;
    TechnologyTreeEntry *const *groups00C;
    const std::int32_t *groupCounts010;

    std::int32_t FindEntry(
        std::int32_t group,
        std::int32_t match000,
        std::uint8_t match008,
        std::uint8_t match009,
        std::uint8_t match00A) const;
};

static_assert(offsetof(TechnologyTreeCatalog, groupCount) == 0x08);
static_assert(offsetof(TechnologyTreeCatalog, groups00C) == 0x0C);
static_assert(offsetof(TechnologyTreeCatalog, groupCounts010) == 0x10);
static_assert(sizeof(TechnologyTreeCatalog) == 0x14);

// Predicate object loaded from state +0x1B8 and queried by 0x005E7380.
struct TechnologyTreeQueryObject {
    std::uint8_t padding000[0x1E3C];
    std::uint32_t state1E3C;

    std::int32_t IsState4() const;
};

static_assert(offsetof(TechnologyTreeQueryObject, state1E3C) == 0x1E3C);
static_assert(sizeof(TechnologyTreeQueryObject) == 0x1E40);

// State object at 0x007912A0. Field names remain positional; the important
// consumers are 0x005B1960, 0x005E7380, 0x005E7450, and 0x005FE2D0.
struct TechnologyTreeStateObject {
    void *vtablePointer;
    std::uint8_t padding004[0x1B8 - 0x004];
    TechnologyTreeQueryObject *query1B8;
    std::uint8_t padding1BC[0x1E0 - 0x1BC];
    std::uint32_t mode1E0;
    std::uint8_t padding1E4[0x424 - 0x1E4];
    void *lookupOwner424;
    std::uint8_t padding428[0x9B1 - 0x428];
    std::uint8_t field9B1;
    std::uint8_t field9B2;
    std::uint8_t padding9B3[0xB44 - 0x9B3];
    std::int32_t fieldB44;
    std::int32_t fieldB48;
    std::uint8_t paddingB4C[0x12AC - 0xB4C];
    TechnologyTreeCatalog *catalog12AC;

    std::uint8_t GetField9B1() const;
    std::uint8_t GetField9B2() const;
    std::int32_t RefreshIfAllowed(std::uint8_t force) const;
    void UpdateFieldB44(std::int32_t previousValue, std::int32_t value);
    void InvokeCallbackSlot18();
    void StateCallback();
};

static_assert(offsetof(TechnologyTreeStateObject, vtablePointer) == 0x00);
static_assert(offsetof(TechnologyTreeStateObject, query1B8) == 0x1B8);
static_assert(offsetof(TechnologyTreeStateObject, field9B1) == 0x9B1);
static_assert(offsetof(TechnologyTreeStateObject, field9B2) == 0x9B2);
static_assert(offsetof(TechnologyTreeStateObject, fieldB44) == 0xB44);
static_assert(offsetof(TechnologyTreeStateObject, fieldB48) == 0xB48);
static_assert(offsetof(TechnologyTreeStateObject, lookupOwner424) == 0x424);
static_assert(offsetof(TechnologyTreeStateObject, catalog12AC) == 0x12AC);
static_assert(offsetof(TechnologyTreeStateObject, mode1E0) == 0x1E0);
static_assert(sizeof(TechnologyTreeStateObject) >= 0x428);

// Partial owner layout recovered from 0x005AF0C0 and 0x005B1960. The screen
// object pointer is at +0x80C. The full owner layout is larger and remains
// packed.
struct OneButtonTechTreeScreen {
    std::uint8_t padding000[0x80C];
    OneButtonTechTreeScreenObject *screenObject;

    std::int32_t DispatchCommand(std::uint32_t command, std::uint32_t argument);
    std::int32_t DispatchCommandFallback(
        std::uint32_t command,
        std::uint32_t argument);
    std::int32_t HandleCommand(
        std::uint32_t argument004,
        std::uint32_t unused008,
        std::uint32_t match00C,
        std::uint32_t match010,
        std::uint32_t match014);
};

static_assert(offsetof(OneButtonTechTreeScreen, screenObject) == 0x80C);

} // namespace aoe2::pc

#endif
