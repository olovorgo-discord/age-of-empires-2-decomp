// Readable 1.0c image target: 0x00419E40 through 0x00419E52, inclusive.
//
// The original routine is a 32-bit thiscall method with one stack argument and
// a 4-byte callee stack cleanup. It stores the argument at RenderManager
// +0x338 and calls the full-map construction routine at 0x00419E60 only when
// the stored value is nonzero.
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

void RenderManager::SetFullMapMode(std::uint32_t mode) {
    fullMapMode = mode;
    if (mode != 0) {
        EnsureFullMapBuffer();
    }
}

}  // namespace aoe2::pc
