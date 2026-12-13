// Readable 1.0c image target range 0x00419610 through 0x004197C7.
// The inventory symbol slot for this routine ends at 0x004197D0.
//
// This 32-bit thiscall method releases all render-data buffers allocated by
// 0x00418F30 and associated graphics objects through 0x006137BE. It first
// releases the ten view
// ICM blocks, seventeen terrain templates, seventeen filter blocks, eighteen
// light blocks, and forty pattern-mask blocks.
//
// It then visits nine blend groups. For each group it walks all thirty-one row
// pointers, releases every non-null row, clears that row pointer, and clears
// the matching active flag. Null rows do not touch their active flags. After
// the row pass it releases and clears the mode table. The entry count at group
// +0x00 is intentionally preserved.
//
// The two blend lookup tables are released next. The routine then calls the
// render-support cleanup method at 0x00586640 on the object referenced from
// RenderManager +0x110. If the dynamically generated SLP object at +0xBF0 is
// present, its destructor at 0x004DB110 runs before its storage is released.
// The destructor releases a format-one internal allocation through
// 0x006139B4 and a format-zero internal allocation through 0x00543950.
// The seventeen LOQ blocks are released last.
//
// The participating RenderManager fields are the support object at +0x110,
// view ICM maps at +0x384, terrain templates at +0x3AC, filter maps at
// +0x3F0, light maps at +0x478, pattern masks at +0x4C0, blend groups at
// +0x560, group mode tables at +0x564, blend masks at +0xBE8, blend
// combinations at +0xBEC, LOQ maps at +0x434, and the dynamically generated
// SLP object at +0xBF0.
//
// All pointer-array elements are cleared whether or not they were null. The
// render-support object pointer itself remains intact because 0x00586640
// cleans its internal state rather than destroying the owning object.
//
// Byte-equivalence verification is still pending.

#include "render.h"

#include <cstdint>

namespace aoe2::pc {

extern "C" void FreeMemory_006137BE(void *pointer);
extern "C" void CleanupRenderSupport_00586640(RenderSupportObject *self);

namespace {

void ClearPointerArray(void **pointers, std::uint32_t pointerCount) {
    for (std::uint32_t index = 0; index < pointerCount; ++index) {
        void *pointer = pointers[index];
        if (pointer != nullptr) {
            FreeMemory_006137BE(pointer);
        }
        pointers[index] = nullptr;
    }
}

} // namespace

void RenderManager::ReleaseRenderData() {
    ClearPointerArray(viewIcmMaps, 10);
    ClearPointerArray(terrainTemplates, 17);
    ClearPointerArray(filterMapBlocks, 17);
    ClearPointerArray(lightMapBlocks, 18);
    ClearPointerArray(patternMaskBlocks, 40);

    for (BlendGroup &group : blendGroups) {
        for (std::uint32_t row = 0; row < 31; ++row) {
            if (group.layerRows[row] != nullptr) {
                FreeMemory_006137BE(group.layerRows[row]);
                group.layerRows[row] = nullptr;
                group.activeLayers[row] = 0;
            }
        }

        if (group.layerTable != nullptr) {
            FreeMemory_006137BE(group.layerTable);
            group.layerTable = nullptr;
        }
    }

    if (blendMaskTable != nullptr) {
        FreeMemory_006137BE(blendMaskTable);
        blendMaskTable = nullptr;
    }
    if (blendCombinationTable != nullptr) {
        FreeMemory_006137BE(blendCombinationTable);
        blendCombinationTable = nullptr;
    }

    CleanupRenderSupport_00586640(renderSupportObject);

    if (renderAssetObject != nullptr) {
        renderAssetObject->Destroy();
        FreeMemory_006137BE(renderAssetObject);
        renderAssetObject = nullptr;
    }

    ClearPointerArray(loqMapBlocks, 17);
}

} // namespace aoe2::pc
