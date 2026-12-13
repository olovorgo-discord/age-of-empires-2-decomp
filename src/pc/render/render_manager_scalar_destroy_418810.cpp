// Readable 1.0c image target range 0x00418810 through 0x00418A06.
//
// The inventory grouping that begins at 0x00418810 continues through
// 0x00418BA0. Nine NOP bytes at 0x00418A07 through 0x00418A0F follow this
// scalar destructor, and a separate initializing method begins at 0x00418A10.
// Fourteen NOP bytes at 0x00418B92 through 0x00418B9F conclude the grouping.
// This source intentionally covers only the scalar destructor.
//
// This 32-bit thiscall method restores the vtable pointer at +0x00 to
// 0x00635F84. It destroys the water-animation dynamic SLP at +0x168, releases
// the terrain buffer, deletes the GDI pen at +0x160, clears the two global
// render-data pointers, and releases the primary render-data set. It then
// destroys three owned objects at +0x18C, +0x190, and +0x194, releases the
// two edge databases, four CRT-owned pointers, two terrain layers, and five
// allocated arrays. If the global state pointer at 0x0078795C is non-null it
// writes zero through both state setters at 0x00576B60 and 0x00576B70. The
// final cleanup drains the node chain at +0x374, destroys the full-map
// surface without clearing its pointer, and invokes the shared base cleanup
// at 0x00560F60 twice.
//
// Byte-equivalence verification is still pending.

#include "../memory/win32_abi.h"

#include "render.h"

namespace aoe2::pc {

extern "C" void FreeMemory_006137BE(void *pointer);
extern "C" void ReleaseMemory_006139B4(void *pointer);

// KERNEL32.DeleteObject import slot at 0x00635034.
extern "C" std::int32_t PC_WINAPI Import_DeleteObject_00635034(void *object);

// Unresolved helper targets at 0x004D70F0, 0x00560F60, 0x00576B60, and
// 0x00576B70.
extern "C" void DestroyOwnedObject_004D70F0(void *self);
extern "C" void DestroyTerrainLayer_00422FC0(TerrainLayer *self);
extern "C" void SetGlobalState144_00576B60(void *self, std::uint32_t value);
extern "C" void SetGlobalState148_00576B70(void *self, std::uint32_t value);

// 0x00421D00 drains the linked node chain at +0x374.
extern "C" void CleanupNodeChain_00421D00(RenderManager *self);
extern "C" void InvokeSharedBaseCleanup_00560F60(RenderManager *self);

// Render-data globals at 0x00683CC0 and 0x00683C80.
extern "C" std::uint32_t RenderDataLoadedFlag_00683CC0;
extern "C" void *RenderDataTablePointer_00683C80;
extern "C" void *GlobalRenderState_0078795C;

void RenderManager::Destroy() {
    vtablePointer = reinterpret_cast<void *>(0x00635f84);

    if (waterAnimationSlp != nullptr) {
        waterAnimationSlp->Destroy();
        FreeMemory_006137BE(waterAnimationSlp);
        waterAnimationSlp = nullptr;
    }

    // 0x0041A440 releases and clears the terrain surface.
    ReleaseTerrainBuffer();

    if (createdPen != nullptr) {
        static_cast<void>(Import_DeleteObject_00635034(createdPen));
        createdPen = nullptr;
    }

    RenderDataLoadedFlag_00683CC0 = 0;
    RenderDataTablePointer_00683C80 = nullptr;
    ReleaseRenderData();

    if (release034c != nullptr) {
        ReleaseMemory_006139B4(release034c);
    }

    if (ownedObject018c != nullptr) {
        DestroyOwnedObject_004D70F0(ownedObject018c);
        FreeMemory_006137BE(ownedObject018c);
    }
    if (ownedObject0190 != nullptr) {
        DestroyOwnedObject_004D70F0(ownedObject0190);
        FreeMemory_006137BE(ownedObject0190);
    }
    if (ownedObject0194 != nullptr) {
        DestroyOwnedObject_004D70F0(ownedObject0194);
        FreeMemory_006137BE(ownedObject0194);
    }

    if (tileEdgeData != nullptr) {
        FreeMemory_006137BE(tileEdgeData);
    }
    if (blockEdgeData != nullptr) {
        FreeMemory_006137BE(blockEdgeData);
    }

    if (release02dc != nullptr) {
        ReleaseMemory_006139B4(release02dc);
    }
    if (release02f0 != nullptr) {
        ReleaseMemory_006139B4(release02f0);
    }

    if (terrainLayerPrimary != nullptr) {
        DestroyTerrainLayer_00422FC0(terrainLayerPrimary);
        FreeMemory_006137BE(terrainLayerPrimary);
    }
    if (terrainLayerSecondary != nullptr) {
        DestroyTerrainLayer_00422FC0(terrainLayerSecondary);
        FreeMemory_006137BE(terrainLayerSecondary);
    }

    for (void *&allocation : allocatedArrays310) {
        if (allocation != nullptr) {
            ReleaseMemory_006139B4(allocation);
        }
    }

    if (GlobalRenderState_0078795C != nullptr) {
        void *globalState = GlobalRenderState_0078795C;
        SetGlobalState144_00576B60(globalState, 0);
        globalState = GlobalRenderState_0078795C;
        SetGlobalState148_00576B70(globalState, 0);
    }

    if (release378 != nullptr) {
        ReleaseMemory_006139B4(release378);
    }

    CleanupNodeChain_00421D00(this);
    nodeChain374 = nullptr;

    if (fullMapSurface != nullptr) {
        fullMapSurface->~GraphicSurface();
        FreeMemory_006137BE(fullMapSurface);
    }

    InvokeSharedBaseCleanup_00560F60(this);
    InvokeSharedBaseCleanup_00560F60(this);
}

} // namespace aoe2::pc
