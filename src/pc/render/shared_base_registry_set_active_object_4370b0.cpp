// Readable 1.0c image target range 0x004370B0 through 0x004370B9.
//
// The inventory grouping is 0x004370B0 through 0x004370C0. Six NOP bytes at
// 0x004370BA through 0x004370BF follow the callable code.
//
// This 32-bit non-const thiscall method receives one active shared-base object
// pointer on the stack, stores it in the global registry at +0x04, and returns
// with RET 4.
// Callable code is 10 bytes: 8B 44 24 04 89 41 04 C2 04 00.
//
// Final linked-image placement remains pending.

#include "render.h"

namespace aoe2::pc {

void SharedBaseRegistry::SetActiveObject(SharedBaseObject *object) {
    reference004 = object;
}

} // namespace aoe2::pc
