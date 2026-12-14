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

// Partial owner layout recovered from 0x005AF0C0. The screen object pointer
// is at +0x80C. The full owner layout is larger and remains packed.
struct OneButtonTechTreeScreen {
    std::uint8_t padding000[0x80C];
    OneButtonTechTreeScreenObject *screenObject;

    std::int32_t DispatchCommand(std::uint32_t command, std::uint32_t argument);
    std::int32_t DispatchCommandFallback(
        std::uint32_t command,
        std::uint32_t argument);
};

static_assert(offsetof(OneButtonTechTreeScreen, screenObject) == 0x80C);

} // namespace aoe2::pc

#endif
