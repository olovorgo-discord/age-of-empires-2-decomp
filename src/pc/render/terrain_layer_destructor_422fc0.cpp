// Readable 1.0c image target range 0x00422FC0 through 0x00423048.
//
// The inventory grouping is 0x00422FC0 through 0x00423050. Seven NOP bytes at
// 0x00423049 through 0x0042304F follow this callable method, and the unrelated
// following method begins at 0x00423050.
//
// This 32-bit thiscall method reads the element count from +0x08. Whenever
// that count is positive it dereferences the array at +0x00 and calls
// 0x006139B4 for every non-null element. The array at +0x00 itself is then
// released when non-null. Afterwards the +0x04, +0x58, +0x5C, +0x60, and
// +0x6C arrays are each released only when non-null. A zero or negative
// element count skips the element loop but still checks all six arrays in
// fixed order. No field is cleared.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void ReleaseMemory_006139B4(void *pointer);

void TerrainLayer::Destroy() {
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
    if (auxiliaryArray058 != nullptr) {
        ReleaseMemory_006139B4(auxiliaryArray058);
    }
    if (auxiliaryArray05C != nullptr) {
        ReleaseMemory_006139B4(auxiliaryArray05C);
    }
    if (auxiliaryArray060 != nullptr) {
        ReleaseMemory_006139B4(auxiliaryArray060);
    }
    if (auxiliaryArray06C != nullptr) {
        ReleaseMemory_006139B4(auxiliaryArray06C);
    }
}

} // namespace aoe2::pc
