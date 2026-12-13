// Readable 1.0c image target: 0x00419E60 through 0x00419EF2, inclusive.
//
// The original routine is a 32-bit thiscall method with no stack arguments.
// It allocates 0x208 bytes, constructs the object named "Full Map Buffer"
// through 0x005A2250, and initializes it through 0x005A24D0. The reconstructed
// allocation helper cites 0x006137B0.
// Byte-equivalence verification is still pending.

#include "render.h"

#include <new>

namespace aoe2::pc {

extern "C" void *AllocateMemory_006137B0(std::uint32_t size);

void RenderManager::EnsureFullMapBuffer() {
    if (fullMapSurface != nullptr) {
        return;
    }

    void *storage = AllocateMemory_006137B0(0x208);
    if (storage == nullptr) {
        fullMapSurface = nullptr;
        return;
    }

    auto *surface = static_cast<GraphicSurface *>(storage);
    surface = new (surface) GraphicSurface("Full Map Buffer", 1);
    fullMapSurface = surface;

    if (surface == nullptr) {
        return;
    }

    surface->Initialize(*renderTarget,
                        dimensions->field18,
                        dimensions->field1c,
                        0,
                        0);
}

}  // namespace aoe2::pc
