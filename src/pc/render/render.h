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

    void Initialize(const void *target, std::uint32_t width, std::uint32_t height, std::uint32_t mode, std::uint32_t flag);
    void Resize(std::uint32_t width, std::uint32_t height, std::uint32_t mode);
    void UpdateOffsets(std::uint32_t offsetX, std::uint32_t offsetY);
};

static_assert(sizeof(GraphicSurface) == 0x208);

struct RenderDimensions {
    std::uint8_t padding000[0x18];
    std::uint32_t field18;
    std::uint32_t field1c;
};

struct RenderSupportObject;
struct TerrainLayer;

// Layout verified from 0x00418F30, 0x00419400, and 0x00419610.
// The original group teardown frees +0x04 and thirty-one pointers from +0x08.
// This produces the verified 0xA4-byte group layout.
struct BlendGroup {
    std::uint32_t layerCount;
    std::uint32_t *layerTable;
    void *layerRows[31];
    std::uint8_t activeLayers[31];
    std::uint8_t padding[1];
};

static_assert(offsetof(BlendGroup, layerCount) == 0x00);
static_assert(offsetof(BlendGroup, layerTable) == 0x04);
static_assert(offsetof(BlendGroup, layerRows) == 0x08);
static_assert(offsetof(BlendGroup, activeLayers) == 0x84);
static_assert(sizeof(BlendGroup) == 0xa4);

struct RenderManager {
    std::uint8_t padding000[0x14];
    std::uint32_t terrainWidth;
    std::uint32_t terrainHeight;
    std::uint8_t padding1c[4];
    const void *primaryRenderTarget;

    std::uint8_t padding024[0x110 - 0x24];
    RenderSupportObject *renderSupportObject;
    std::uint8_t padding114[0x198 - 0x114];
    void *tileEdgeData;
    void *blockEdgeData;
    std::uint8_t padding1a0[0x1b4 - 0x1a0];
    std::uint8_t edgeTransitionTable[0x100];
    std::uint8_t padding2b4[0x2e4 - 0x2b4];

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

    std::uint8_t padding35c[0x384 - 0x35c];
    void *viewIcmMaps[10];
    void *terrainTemplates[17];
    void *filterMapBlocks[17];
    void *loqMapBlocks[17];
    void *lightMapBlocks[18];
    void *patternMaskBlocks[40];

    BlendGroup blendGroups[9];
    std::uint32_t blendCoordinates[49];

    std::uint32_t *blendMaskTable;
    std::uint8_t (*blendCombinationTable)[4];
    void *renderAssetObject;

    void SetFullMapMode(std::uint32_t mode);
    const void *GetActiveRenderTarget() const;

    void LoadEdgeData();
    void LoadRenderData();
    void ReleaseRenderData();
    void BuildBlendTables();
    void EnsureFullMapBuffer();
    bool EnsureTerrainBuffer();
    void ReleaseFullMapBuffer();
    void ReleaseTerrainBuffer();
};

static_assert(offsetof(RenderManager, terrainWidth) == 0x14);
static_assert(offsetof(RenderManager, renderSupportObject) == 0x110);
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
static_assert(offsetof(RenderManager, tileEdgeData) == 0x198);
static_assert(offsetof(RenderManager, blockEdgeData) == 0x19c);
static_assert(offsetof(RenderManager, edgeTransitionTable) == 0x1b4);
static_assert(offsetof(RenderManager, viewIcmMaps) == 0x384);
static_assert(offsetof(RenderManager, terrainTemplates) == 0x3ac);
static_assert(offsetof(RenderManager, filterMapBlocks) == 0x3f0);
static_assert(offsetof(RenderManager, loqMapBlocks) == 0x434);
static_assert(offsetof(RenderManager, lightMapBlocks) == 0x478);
static_assert(offsetof(RenderManager, patternMaskBlocks) == 0x4c0);
static_assert(offsetof(RenderManager, blendGroups) == 0x560);
static_assert(offsetof(RenderManager, blendCoordinates) == 0xb24);
static_assert(offsetof(RenderManager, blendMaskTable) == 0xbe8);
static_assert(offsetof(RenderManager, blendCombinationTable) == 0xbec);
static_assert(offsetof(RenderManager, renderAssetObject) == 0xbf0);
static_assert(sizeof(RenderManager) >= 0xbf4);

} // namespace aoe2::pc

#endif
