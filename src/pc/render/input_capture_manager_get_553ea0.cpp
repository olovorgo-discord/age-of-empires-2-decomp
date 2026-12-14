// Readable 1.0c image target range 0x00553EA0 through 0x00553EA3.
//
// The inventory grouping is 0x00553EA0 through 0x00553EB0. Twelve NOP bytes at
// 0x00553EA4 through 0x00553EAF follow the callable code.
//
// This 32-bit const thiscall method returns the active-target pointer stored
// at manager +0x04. It takes no stack argument and does not modify any field.
// Callable code is 4 bytes: 8B 41 04 C3.
//
// Final linked-image placement remains pending.

#include "render.h"

namespace aoe2::pc {

void *InputCaptureManager::GetActiveTarget() const {
    return activeTarget004;
}

} // namespace aoe2::pc