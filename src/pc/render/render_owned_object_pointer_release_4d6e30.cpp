// Readable 1.0c image target range 0x004D6E30 through 0x004D6E79.
//
// The inventory grouping is 0x004D6E30 through 0x004D6E80. Seven NOP bytes at
// 0x004D6E79 through 0x004D6E7F follow this callable method, and the unrelated
// following method begins at 0x004D6E80.
//
// This 32-bit thiscall method reads the signed element count from +0x08. For a
// positive count it dereferences the primary array at +0x00 and releases every
// non-null element through 0x006139B4. The primary array itself is released
// when non-null. The secondary array at +0x04 is then released when non-null.
// A zero or negative element count skips the element loop.
// No field is cleared.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void ReleaseMemory_006139B4(void *pointer);

void RenderOwnedObject::ReleasePointerList() {
    if (elementCount > 0) {
        for (std::int32_t index = 0; index < elementCount; ++index) {
            if (primaryArray[index] != nullptr) {
                ReleaseMemory_006139B4(primaryArray[index]);
            }
        }
    }
    if (primaryArray != nullptr) {
        ReleaseMemory_006139B4(primaryArray);
    }
    if (secondaryArray != nullptr) {
        ReleaseMemory_006139B4(secondaryArray);
    }
}

} // namespace aoe2::pc
