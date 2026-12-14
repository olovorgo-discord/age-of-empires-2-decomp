// Readable 1.0c image target ranges:
//   0x005AF0C0 through 0x005AF11D
//   0x0051DCB0 through 0x0051DCB2
//
// Eleven NOP bytes at 0x0051DCB5 through 0x0051DCBF complete the fallback
// grouping through 0x0051DCC0.
//
// 0x005AF0C0 is a 32-bit thiscall command dispatcher. It takes command and
// argument values as stack arguments and returns with RET 8. For command
// 0x17D3 it reads the screen object at +0x80C, selects that object through
// 0x00560320 on the registry at 0x007861B8 using its shared-base name, and
// deletes the registry entry named at 0x0066F310, "One Button Tech Tree
// Screen", through 0x00560510.
//
// For every command it tries the screen object's vtable slot +0x64. If the
// screen object is null or that callback returns zero, it calls the fallback
// at 0x0051DCB0. The original fallback clears EAX and returns with RET 8.
//
// Byte-equivalence verification is still pending.

#include "one_button_tech_tree.h"

#include <cstddef>
#include <cstring>

extern "C" aoe2::pc::SharedBaseRegistry SharedBaseRegistry_007861B8;
extern "C" const char16_t OneButtonTechTreeScreenName_0066F310[];

namespace aoe2::pc {

namespace {

using CommandCallback =
    std::int32_t (OneButtonTechTreeScreenObject::*)(
        std::uint32_t,
        std::uint32_t) const;

static_assert(sizeof(CommandCallback) >= sizeof(void *));

std::int32_t InvokeCommandCallback(
    OneButtonTechTreeScreenObject *screen,
    std::uint32_t command,
    std::uint32_t argument) {
    void *const *vtable = static_cast<void *const *>(screen->vtablePointer);
    void *vtableEntry = vtable[0x64 / sizeof(void *)];

    alignas(CommandCallback) unsigned char callbackStorage[
        sizeof(CommandCallback)
    ] = {};
    std::memcpy(callbackStorage, &vtableEntry, sizeof(vtableEntry));

    CommandCallback callback;
    std::memcpy(&callback, callbackStorage, sizeof(callback));
    return (screen->*callback)(command, argument);
}

} // namespace

std::int32_t OneButtonTechTreeScreen::DispatchCommand(
    std::uint32_t command,
    std::uint32_t argument) {
    if (command == 0x17D3) {
        const char16_t *screenName = screenObject->GetSharedBaseName();
        SharedBaseRegistry_007861B8.SelectObjectByName(screenName, nullptr);
        SharedBaseRegistry_007861B8.DeleteObjectByName(
            OneButtonTechTreeScreenName_0066F310);
    }

    if (screenObject != nullptr) {
        const std::int32_t result =
            InvokeCommandCallback(screenObject, command, argument);
        if (result != 0) {
            return result;
        }
    }

    return DispatchCommandFallback(command, argument);
}

std::int32_t OneButtonTechTreeScreen::DispatchCommandFallback(
    std::uint32_t command,
    std::uint32_t argument) {
    static_cast<void>(command);
    static_cast<void>(argument);
    return 0;
}

} // namespace aoe2::pc
