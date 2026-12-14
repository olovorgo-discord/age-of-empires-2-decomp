// Readable 1.0c image target range 0x00438F30 through 0x00438F33.
//
// The inventory grouping is 0x00438F30 through 0x00438F40. Twelve NOP bytes
// at 0x00438F34 through 0x00438F3F follow this callable getter, and the
// unrelated following method begins at 0x00438F40.
//
// This 32-bit const thiscall getter loads the 16-bit shared-base code-unit
// name from +0x1C into EAX and returns without clearing or validating it.
//
// The final MSVC COFF callable contains exactly these four bytes.
// 8B 41 1C C3
//
// Final linked-image placement remains pending.

#include "render.h"

namespace aoe2::pc {

const char16_t *SharedBaseObject::GetSharedBaseName() const {
    return sharedBaseName;
}

} // namespace aoe2::pc
