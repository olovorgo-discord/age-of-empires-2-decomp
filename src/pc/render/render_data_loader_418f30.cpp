// Readable 1.0c image target range 0x00418F30 through 0x004193F6.
// The 0x00418F30 symbol slot extends to 0x00419400 with nine alignment NOPs.
//
// This 32-bit thiscall method loads the fixed PC render-data files. It first
// allocates a 0x110-byte reader through 0x006137B0 and constructs it from
// "DATA\\VIEW_ICM.DAT" through 0x00542B70. Ten fixed 0x8000-byte ICM blocks are
// then allocated and read.
//
// The target helpers are open at 0x00542D10, exact reads at 0x00542EA0, and
// close at 0x00542DD0. Reopening through helper 0x00542CE0 closes the current
// reader, replaces its path, and opens the next file.
//
// The remaining files use four-byte little-endian size prefixes. Seventeen
// STemplet blocks carry two offsets at +0x14 and +0x18 that are rebased by
// adding each block's runtime address. Seventeen filter blocks, eighteen light
// blocks, forty pattern-mask blocks, and finally seventeen LOQ blocks reuse the
// size-prefixed form without pointer rebasing.
//
// blendomatic.dat starts with two four-byte words consumed by the original
// loader but ignored thereafter. Nine fixed groups follow. Each group reads a
// layer count, thirty-one non-zero-normalized active flags, a count-by-four
// table, and one count-byte row for each active layer. The thirty-one row
// pointers always begin at group +0x08; inactive rows remain null.
//
// On success, 0xB24 and 0xBE4 receive the same ascending odd sequence 1, 5,
// ..., 97 from opposite directions. Their 49-word span therefore shares one
// word at 0xB84. The loader then calls the blend-table constructor at
// 0x00419400, constructs a 0x1C-byte dynamically generated SLP at 0x004DB010
// from the terrain-template pointer, stores it at +0xBF0, sets the global flag
// at 0x00683CC0 to one, and stores the address of the ten view-ICM pointers at
// 0x00683C80. Any I/O failure falls through to reader close and deallocation
// without publishing the two success globals.
//
// Byte-equivalence verification is still pending.

#include "binary_file_reader.h"
#include "render.h"

#include <cstddef>
#include <cstdint>
#include <new>

namespace aoe2::pc {

extern "C" void *AllocateMemory_006137B0(std::uint32_t size);
extern "C" void FreeMemory_006137BE(void *pointer);
extern "C" void *__stdcall ConstructDynamicallyGeneratedSlp_004DB010(void *terrainTemplates);

extern "C" std::uint32_t RenderDataLoadedFlag_00683CC0;
extern "C" void *RenderDataTablePointer_00683C80;

namespace {

constexpr std::uint32_t kViewIcmBlockSize = 0x8000;
constexpr std::uint32_t kViewIcmBlockCount = 10;
constexpr std::uint32_t kTerrainTemplateCount = 17;
constexpr std::uint32_t kFilterMapBlockCount = 17;
constexpr std::uint32_t kLoqMapBlockCount = 17;
constexpr std::uint32_t kLightMapBlockCount = 18;
constexpr std::uint32_t kPatternMaskBlockCount = 40;
constexpr std::uint32_t kBlendGroupCount = 9;
constexpr std::uint32_t kBlendLayerRowCount = 31;

// STemplet blocks have at least 0x1C bytes on the retail disc. The original
// loader adds the runtime block address to both fields without validating the
// payload size.
struct TerrainTemplateBlock {
    std::uint8_t header[0x14];
    std::uintptr_t offset14;
    std::uintptr_t offset18;
};

static_assert(offsetof(TerrainTemplateBlock, offset14) == 0x14);
static_assert(offsetof(TerrainTemplateBlock, offset18) == 0x18);

bool OpenNextFile(BinaryFileReader &reader, const char *fileName) {
    static_cast<void>(reader.Close());
    return reader.OpenPath(fileName);
}

bool LoadViewIcmMaps(RenderManager &manager, BinaryFileReader &reader) {
    for (std::uint32_t index = 0; index < kViewIcmBlockCount; ++index) {
        void *block = AllocateMemory_006137B0(kViewIcmBlockSize);
        manager.viewIcmMaps[index] = block;
        if (!reader.Read(block, kViewIcmBlockSize)) {
            return false;
        }
    }
    return true;
}

bool LoadTerrainTemplates(RenderManager &manager, BinaryFileReader &reader) {
    for (std::uint32_t index = 0; index < kTerrainTemplateCount; ++index) {
        std::uint32_t blockSize = 0;
        if (!reader.Read(&blockSize, sizeof(blockSize))) {
            return false;
        }

        void *storage = AllocateMemory_006137B0(blockSize);
        manager.terrainTemplates[index] = storage;
        if (blockSize == 0) {
            continue;
        }
        if (!reader.Read(storage, blockSize)) {
            return false;
        }

        auto *block = static_cast<TerrainTemplateBlock *>(storage);
        block->offset14 += reinterpret_cast<std::uintptr_t>(block);
        block->offset18 += reinterpret_cast<std::uintptr_t>(block);
    }
    return true;
}

bool LoadSizedBlocks(BinaryFileReader &reader, void **blocks, std::uint32_t blockCount) {
    for (std::uint32_t index = 0; index < blockCount; ++index) {
        std::uint32_t blockSize = 0;
        if (!reader.Read(&blockSize, sizeof(blockSize))) {
            return false;
        }

        void *block = AllocateMemory_006137B0(blockSize);
        blocks[index] = block;
        if (blockSize == 0) {
            continue;
        }
        if (!reader.Read(block, blockSize)) {
            return false;
        }
    }
    return true;
}

bool LoadBlendData(RenderManager &manager, BinaryFileReader &reader) {
    std::uint32_t groupCountWord = 0;
    std::uint32_t layerCountWord = 0;
    if (!reader.Read(&groupCountWord, sizeof(groupCountWord)) || !reader.Read(&layerCountWord, sizeof(layerCountWord))) {
        return false;
    }

    // Both header words are read by the original routine but its group and row
    // counts are encoded as immediate loop bounds.
    static_cast<void>(groupCountWord);
    static_cast<void>(layerCountWord);

    for (std::uint32_t groupIndex = 0; groupIndex < kBlendGroupCount; ++groupIndex) {
        BlendGroup &group = manager.blendGroups[groupIndex];

        if (!reader.Read(&group.layerCount, sizeof(group.layerCount))) {
            return false;
        }

        for (std::uint32_t rowIndex = 0; rowIndex < kBlendLayerRowCount; ++rowIndex) {
            std::uint8_t active = 0;
            if (!reader.Read(&active, sizeof(active))) {
                return false;
            }
            group.activeLayers[rowIndex] = active != 0;
            group.layerRows[rowIndex] = nullptr;
        }

        const std::uint32_t tableByteCount = group.layerCount * 4;
        group.layerTable = static_cast<std::uint32_t *>(AllocateMemory_006137B0(tableByteCount));
        if (!reader.Read(group.layerTable, tableByteCount)) {
            return false;
        }

        for (std::uint32_t rowIndex = 0; rowIndex < kBlendLayerRowCount; ++rowIndex) {
            if (!group.activeLayers[rowIndex]) {
                continue;
            }

            group.layerRows[rowIndex] = AllocateMemory_006137B0(group.layerCount);
            if (!reader.Read(group.layerRows[rowIndex], group.layerCount)) {
                return false;
            }
        }
    }
    return true;
}

void InitializeBlendCoordinateSpan(RenderManager &manager) {
    for (std::uint32_t index = 0; index < 25; ++index) {
        const std::uint32_t value = 1 + index * 4;
        manager.blendCoordinates[index] = value;
        manager.blendCoordinates[48 - index] = value;
    }
}

} // namespace

void RenderManager::LoadRenderData() {
    void *readerStorage = AllocateMemory_006137B0(0x110);
    auto *reader = static_cast<BinaryFileReader *>(readerStorage);

    if (readerStorage == nullptr || reader == nullptr) {
        return;
    }
    reader = new (readerStorage) BinaryFileReader("DATA\\VIEW_ICM.DAT");

    const bool loaded = reader->Open() && LoadViewIcmMaps(*this, *reader) && OpenNextFile(*reader, "DATA\\STEMPLET.DAT") &&
                        LoadTerrainTemplates(*this, *reader) && OpenNextFile(*reader, "DATA\\FilterMaps.dat") &&
                        LoadSizedBlocks(*reader, filterMapBlocks, kFilterMapBlockCount) && OpenNextFile(*reader, "DATA\\LightMaps.dat") &&
                        LoadSizedBlocks(*reader, lightMapBlocks, kLightMapBlockCount) && OpenNextFile(*reader, "DATA\\PatternMasks.dat") &&
                        LoadSizedBlocks(*reader, patternMaskBlocks, kPatternMaskBlockCount) && OpenNextFile(*reader, "DATA\\blendomatic.dat") &&
                        LoadBlendData(*this, *reader) && OpenNextFile(*reader, "DATA\\LoqMaps.dat") &&
                        LoadSizedBlocks(*reader, loqMapBlocks, kLoqMapBlockCount);

    if (loaded) {
        InitializeBlendCoordinateSpan(*this);
        BuildBlendTables();

        void *assetStorage = AllocateMemory_006137B0(0x1c);
        void *asset = nullptr;
        if (assetStorage != nullptr) {
            asset = ConstructDynamicallyGeneratedSlp_004DB010(terrainTemplates);
        }
        renderAssetObject = asset;

        RenderDataLoadedFlag_00683CC0 = 1;
        RenderDataTablePointer_00683C80 = viewIcmMaps;
    }

    static_cast<void>(reader->Close());
    FreeMemory_006137BE(reader);
}

} // namespace aoe2::pc
