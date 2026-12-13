// Readable 1.0c image target: 0x0041A470 through 0x0041A67B, inclusive.
//
// The original routine is a 32-bit thiscall method with no stack arguments.
// It returns true when the terrain surface at +0x344 is non-null. If both
// terrain dimensions at +0x14 and +0x18 are zero, it returns true before
// allocating the surface. Otherwise it allocates 0x208 bytes, constructs the
// object named "Terrain Buffer" through 0x005A2250, stores it at +0x344, and
// initializes it through 0x005A24D0.
//
// For a positive height, the routine resizes the surface through 0x005A2840,
// clears the fields at +0x2E4 and +0x2E8, calls the offset updater at
// 0x005A2EE0 with (0, 0), and rebuilds two 0x7C-byte terrain layers through
// 0x00422EF0. The layer geometry uses a padded height of height + 450.
// Finally, 0x004231A0 assigns signed bounds (0, 0, width - 1, height - 1) to
// both layers.
//
// The original calls at 0x00422EF0, 0x00422FC0, and 0x004231A0 use ECX as the
// implicit this pointer. This reconstruction passes the layer pointer as an
// explicit first argument. Allocation and release use 0x006137B0 and
// 0x006137BE. Byte-equivalence verification is still pending.

#include "render.h"

#include <new>

namespace aoe2::pc {

extern "C" void *AllocateMemory_006137B0(std::uint32_t size);
extern "C" void FreeMemory_006137BE(void *pointer);
extern "C" void DestroyTerrainLayer_00422FC0(TerrainLayer *self);
extern "C" void InitializeTerrainLayer_00422EF0(
    TerrainLayer *self,
    std::uint32_t twice_extent,
    std::uint32_t extent,
    std::uint32_t stride,
    std::int32_t left,
    std::int32_t right,
    std::uint32_t maximum_cells);
extern "C" void SetTerrainLayerBounds_004231A0(
    TerrainLayer *self,
    std::int32_t left,
    std::int32_t top,
    std::int32_t right,
    std::int32_t bottom);

bool RenderManager::EnsureTerrainBuffer() {
    if (terrainWidth == 0 && terrainHeight == 0) {
        return true;
    }

    if (terrainSurface == nullptr) {
        void *storage = AllocateMemory_006137B0(0x208);
        if (storage == nullptr) {
            terrainSurface = nullptr;
            return false;
        }

        auto *surface = static_cast<GraphicSurface *>(storage);
        surface = new (surface) GraphicSurface("Terrain Buffer", 0);
        terrainSurface = surface;
        surface->Initialize(primaryRenderTarget,
                            terrainWidth,
                            terrainHeight,
                            1,
                            0);
    }

    if (terrainSurface == nullptr) {
        return false;
    }
    if (terrainHeight == 0) {
        return true;
    }

    terrainSurface->Resize(terrainWidth, terrainHeight, 1);
    terrainField2E4 = 0;
    terrainField2E8 = 0;
    terrainSurface->UpdateOffsets(0, 0);

    TerrainLayer **layer_slots[2] = {
        &terrainLayerPrimary,
        &terrainLayerSecondary,
    };

    for (TerrainLayer **layer_slot : layer_slots) {
        if (*layer_slot != nullptr) {
            DestroyTerrainLayer_00422FC0(*layer_slot);
            FreeMemory_006137BE(*layer_slot);
            *layer_slot = nullptr;
        }

        void *storage = AllocateMemory_006137B0(0x7c);
        if (storage == nullptr) {
            *layer_slot = nullptr;
            continue;
        }

        auto *layer = static_cast<TerrainLayer *>(storage);
        const std::uint32_t extent = terrainHeight + 0x1c2;
        InitializeTerrainLayer_00422EF0(
            layer,
            extent * 2,
            extent,
            0x50,
            -200,
            static_cast<std::int32_t>(terrainHeight + 0xf9),
            0x28);
        *layer_slot = layer;
    }

    for (TerrainLayer **layer_slot : layer_slots) {
        if (*layer_slot == nullptr) {
            continue;
        }
        SetTerrainLayerBounds_004231A0(
            *layer_slot,
            0,
            0,
            static_cast<std::int32_t>(terrainWidth - 1),
            static_cast<std::int32_t>(terrainHeight - 1));
    }

    return terrainSurface != nullptr;
}

}  // namespace aoe2::pc
