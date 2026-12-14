// Readable 1.0c image target range 0x004D70F0 through 0x004D714B.
//
// The inventory grouping is 0x004D70F0 through 0x004D7150. Four NOP bytes at
// 0x004D714C through 0x004D714F follow this callable method, and the unrelated
// following method begins at 0x004D7150.
//
// This 32-bit thiscall method releases the five array pointers at +0x3C
// through +0x4C through 0x006139B4, each only when non-null. It then invokes the pointer-list
// release method at 0x004D6E30 on the same object.
// No field is cleared.
// This method does not release the RenderOwnedObject storage itself. Both
// 0x00418810 and 0x0041A2B0 call this method first and then release the owner
// storage through 0x006137BE.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void ReleaseMemory_006139B4(void *pointer);

void RenderOwnedObject::Destroy() {
    for (void *&allocation : allocatedArrays03C) {
        if (allocation != nullptr) {
            ReleaseMemory_006139B4(allocation);
        }
    }

    ReleasePointerList();
}

} // namespace aoe2::pc
