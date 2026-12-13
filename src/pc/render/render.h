#ifndef AOE2_PC_RENDER_H
#define AOE2_PC_RENDER_H

#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

static_assert(sizeof(void *) == 4, "the PC reconstruction targets 32-bit x86");

class GraphicSurface {
public:
    GraphicSurface(const char *name, std::uint32_t type);
    ~GraphicSurface();

    void Initialize(std::uint32_t target,
                    std::uint32_t field18,
                    std::uint32_t field1c,
                    std::uint32_t field0,
                    std::uint32_t field1);
};

struct RenderDimensions {
    std::uint8_t padding000[0x18];
    std::uint32_t field18;
    std::uint32_t field1c;
};

struct RenderManager {
    std::uint8_t padding000[0x20];
    const void *primaryRenderTarget;
    std::uint8_t padding024[0x338 - 0x24];

    std::uint32_t fullMapMode;
    GraphicSurface *fullMapSurface;
    const RenderDimensions *dimensions;
    GraphicSurface *terrainSurface;

    void SetFullMapMode(std::uint32_t mode);
    const void *GetActiveRenderTarget() const;

    void EnsureFullMapBuffer();
    void ReleaseFullMapBuffer();
    void ReleaseTerrainBuffer();
};

static_assert(offsetof(RenderManager, primaryRenderTarget) == 0x20);
static_assert(offsetof(RenderManager, fullMapMode) == 0x338);
static_assert(offsetof(RenderManager, fullMapSurface) == 0x33c);
static_assert(offsetof(RenderManager, dimensions) == 0x340);
static_assert(offsetof(RenderManager, terrainSurface) == 0x344);

}  // namespace aoe2::pc

#endif
