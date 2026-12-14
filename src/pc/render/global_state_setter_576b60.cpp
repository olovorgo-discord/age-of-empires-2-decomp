// Readable 1.0c image target range 0x00576B60 through 0x00576B6C.
//
// The inventory grouping is 0x00576B60 through 0x00576B70. Three NOP bytes at
// 0x00576B6D through 0x00576B6F follow this callable method.
//
// This 32-bit thiscall setter takes one four-byte stack argument, stores it
// at GlobalStateObject +0x144, and returns with ret 4.
//
// Byte-equivalence verification is still pending for the final linked image.

#include "render.h"

namespace aoe2::pc {

void GlobalStateObject::SetStateField144(std::uint32_t value) {
    stateField144 = value;
}

} // namespace aoe2::pc
