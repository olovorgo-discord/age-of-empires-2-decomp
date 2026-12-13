// Readable 1.0c image target: 0x00419F00 through 0x00419F34, inclusive.
//
// The original routine is a 32-bit thiscall method with no stack arguments.
// It destroys the full-map surface through 0x005A2390, releases its storage
// through 0x006137BE, clears the surface pointer at +0x33C, and clears the
// companion pointer at +0x338 in both branches.
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void FreeMemory_006137BE(void *pointer);

void RenderManager::ReleaseFullMapBuffer() {
    if (fullMapSurface != nullptr) {
        fullMapSurface->~GraphicSurface();
        FreeMemory_006137BE(fullMapSurface);
        fullMapSurface = nullptr;
    }
    fullMapAuxiliaryPointer = nullptr;
}

}  // namespace aoe2::pc
