#ifndef AOE2_PC_RENDER_H
#define AOE2_PC_RENDER_H

#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

static_assert(sizeof(void *) == 4, "the PC reconstruction targets 32-bit x86");

class GraphicSurface {
public:
    std::uint8_t storage[0x208];
    GraphicSurface(const char *name, std::uint32_t type);
    ~GraphicSurface();

    void Initialize(const void *target,
                    std::uint32_t width,
                    std::uint32_t height,
                    std::uint32_t mode,
                    std::uint32_t flag);
    void Resize(std::uint32_t width, std::uint32_t height, std::uint32_t mode);
    void UpdateOffsets(std::uint32_t offsetX, std::uint32_t offsetY);
};

static_assert(sizeof(GraphicSurface) == 0x208);

struct RenderDimensions {
    std::uint8_t padding000[0x18];
    std::uint32_t field18;
    std::uint32_t field1c;
};

struct TerrainLayer;

struct RenderManager {
    std::uint8_t padding000[0x14];
    std::uint32_t terrainWidth;
    std::uint32_t terrainHeight;
    std::uint8_t padding1c[4];
    const void *primaryRenderTarget;

    std::uint8_t padding024[0x2e4 - 0x24];
    std::uint32_t terrainField2E4;
    std::uint32_t terrainField2E8;

    std::uint8_t padding2ec[0x338 - 0x2ec];
    std::uint32_t fullMapMode;
    GraphicSurface *fullMapSurface;
    const RenderDimensions *dimensions;
    GraphicSurface *terrainSurface;

    std::uint8_t padding348[0x354 - 0x348];
    TerrainLayer *terrainLayerPrimary;
    TerrainLayer *terrainLayerSecondary;

    std::uint8_t padding35c[4];
    std::uint8_t padding360[0xbe8 - 0x360];
    std::uint32_t *blendMaskTable;
    std::uint8_t (*blendCombinationTable)[4];

    void SetFullMapMode(std::uint32_t mode);
    const void *GetActiveRenderTarget() const;

    void BuildBlendTables();
    void EnsureFullMapBuffer();
    bool EnsureTerrainBuffer();
    void ReleaseFullMapBuffer();
    void ReleaseTerrainBuffer();
};

static_assert(offsetof(RenderManager, terrainWidth) == 0x14);
static_assert(offsetof(RenderManager, terrainHeight) == 0x18);
static_assert(offsetof(RenderManager, primaryRenderTarget) == 0x20);
static_assert(offsetof(RenderManager, terrainField2E4) == 0x2e4);
static_assert(offsetof(RenderManager, terrainField2E8) == 0x2e8);
static_assert(offsetof(RenderManager, fullMapMode) == 0x338);
static_assert(offsetof(RenderManager, fullMapSurface) == 0x33c);
static_assert(offsetof(RenderManager, dimensions) == 0x340);
static_assert(offsetof(RenderManager, terrainSurface) == 0x344);
static_assert(offsetof(RenderManager, terrainLayerPrimary) == 0x354);
static_assert(offsetof(RenderManager, terrainLayerSecondary) == 0x358);
static_assert(offsetof(RenderManager, blendMaskTable) == 0xbe8);
static_assert(offsetof(RenderManager, blendCombinationTable) == 0xbec);

}  // namespace aoe2::pc

#endif
