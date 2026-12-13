// Readable 1.0c image target: 0x00419F40 through 0x00419F56, inclusive.
//
// The original routine is a 32-bit const thiscall getter with no stack
// arguments. It returns the full-map surface only when the mode at +0x338 is
// exactly 1 and the surface pointer at +0x33C is non-null. Otherwise it
// returns the primary render target at +0x20.
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

const void *RenderManager::GetActiveRenderTarget() const {
    if (fullMapMode != 1) {
        return primaryRenderTarget;
    }
    if (fullMapSurface != nullptr) {
        return fullMapSurface;
    }
    return primaryRenderTarget;
}

}  // namespace aoe2::pc
