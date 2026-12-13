// Readable 1.0c image target range 0x004DB110 through 0x004DB16C.
//
// This 32-bit thiscall destructor has no stack arguments. It examines the
// internal allocation at +0x0C. For format one it releases the allocation
// through 0x006139B4. For format zero it calls 0x00543950 with the allocation
// and the allocation size at +0x04. Other formats retain the allocation.
//
// If the frame-array pointer at +0x08 is non-null and the signed frame count at
// +0x18 is greater than zero, the original calls 0x004DC160 with the loop
// counter as its index. The counter starts at zero and increments after every
// call. The frame array is then released through 0x006137BE. No object fields
// are cleared.
//
// The inventory grouping that begins at 0x004DB110 continues through
// 0x004DB380. The next callable routine starts at 0x004DB170.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void ReleaseMemory_006139B4(void *pointer);
extern "C" std::int32_t DecommitVirtualMemory_00543950(
    void *address, std::uint32_t size);
extern "C" void FreeMemory_006137BE(void *pointer);

void DynamicSlp::Destroy() {
    if (allocation != nullptr) {
        if (format == 1) {
            ReleaseMemory_006139B4(allocation);
        }
        if (format == 0) {
            DecommitVirtualMemory_00543950(allocation, allocationSize);
        }
    }

    if (frameArray != nullptr) {
        if (frameCount > 0) {
            for (std::int32_t index = 0; index < frameCount; ++index) {
                static_cast<void>(DestroyFrameAt(static_cast<std::uint32_t>(index)));
            }
        }
        FreeMemory_006137BE(frameArray);
    }
}

} // namespace aoe2::pc
