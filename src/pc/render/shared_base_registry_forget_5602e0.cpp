// Readable 1.0c image target range 0x005602E0 through 0x00560314.
//
// The inventory grouping is 0x005602E0 through 0x00560320. Nine NOP bytes at
// 0x00560317 through 0x0056031F follow this callable method, and the
// unrelated following method begins at 0x00560320.
//
// This 32-bit thiscall method receives one SharedBaseObject pointer on the
// stack. It conditionally clears the matching references at +0x10, +0x04,
// +0x08, +0x0C, and +0x1C, in that original test order. References that point
// to another object are retained. The sentinel at +0x14 and the count at
// +0x18 are not modified.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

void SharedBaseRegistry::ClearReferencesToObject(SharedBaseObject *object) {
    if (reference010 == object) {
        reference010 = nullptr;
    }
    if (reference004 == object) {
        reference004 = nullptr;
    }
    if (reference008 == object) {
        reference008 = nullptr;
    }
    if (reference00C == object) {
        reference00C = nullptr;
    }
    if (reference01C == object) {
        reference01C = nullptr;
    }
}

} // namespace aoe2::pc
