// Readable 1.0c image target: 0x0041A440 through 0x0041A46A, inclusive.
//
// The original routine is a 32-bit thiscall method with no stack arguments.
// It destroys the terrain surface through 0x005A2390, releases its storage
// through 0x006137BE, and clears the terrain-surface pointer at +0x344.
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void FreeMemory_006137BE(void *pointer);

void RenderManager::ReleaseTerrainBuffer() {
    if (terrainSurface != nullptr) {
        terrainSurface->~GraphicSurface();
        FreeMemory_006137BE(terrainSurface);
        terrainSurface = nullptr;
    }
}

}  // namespace aoe2::pc
