// Readable 1.0c image target range 0x004DC160 through 0x004DC1B2.
//
// This 32-bit thiscall method takes one stack argument and returns a Boolean.
// The DynamicSlp frame-array pointer is at +0x08. The method reads the entry
// addressed by index, returns false for a null entry, and otherwise releases
// the non-null resources at frame +0x0C and +0x10 before releasing the frame
// itself. It returns true after those releases and does not clear the frame
// array entry or either resource pointer. All three releases use
// 0x006137BE.
//
// The inventory grouping that begins at 0x004DC160 continues through
// 0x004DC660. The next callable routine starts at 0x004DC1C0.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void FreeMemory_006137BE(void *pointer);

bool DynamicSlp::DestroyFrameAt(std::uint32_t index) {
    auto *frame = static_cast<DynamicSlpFrame *>(frameArray[index]);
    if (frame == nullptr) {
        return false;
    }

    if (frame->resource00c != nullptr) {
        FreeMemory_006137BE(frame->resource00c);
    }
    if (frame->resource010 != nullptr) {
        FreeMemory_006137BE(frame->resource010);
    }
    FreeMemory_006137BE(frame);
    return true;
}

} // namespace aoe2::pc
