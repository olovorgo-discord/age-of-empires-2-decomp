// Readable 1.0c image target range 0x00576B70 through 0x00576B7C.
//
// The inventory grouping is 0x00576B70 through 0x00576B80. Three NOP bytes at
// 0x00576B7D through 0x00576B7F follow this callable method.
//
// This 32-bit thiscall setter takes one four-byte stack argument, stores it
// at GlobalStateObject +0x148, and returns with ret 4.
//
// Byte-equivalence verification is still pending for the final linked image.

#include "render.h"

namespace aoe2::pc {

void GlobalStateObject::SetStateField148(std::uint32_t value) {
    stateField148 = value;
}

} // namespace aoe2::pc
