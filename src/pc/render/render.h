#ifndef AOE2_PC_RENDER_H
#define AOE2_PC_RENDER_H

#include "../memory/win32_abi.h"

#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

struct SharedBaseObject;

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

// Layout verified from the global-state setters at 0x00576B60 and
// 0x00576B70. The field names remain positional because the surrounding
// code has not yet established their higher-level meaning.
struct GlobalStateObject {
    std::uint8_t padding000[0x144];
    std::uint32_t stateField144;
    std::uint32_t stateField148;

    void SetStateField144(std::uint32_t value);
    void SetStateField148(std::uint32_t value);
};

static_assert(offsetof(GlobalStateObject, stateField144) == 0x144);
static_assert(offsetof(GlobalStateObject, stateField148) == 0x148);
static_assert(sizeof(GlobalStateObject) >= 0x14c);

// Layout verified from the node-chain cleanup at 0x00421D00. The first dword
// of each chain node is the next-node pointer.
struct RenderManagerLinkedNode {
    RenderManagerLinkedNode *next;
};

static_assert(offsetof(RenderManagerLinkedNode, next) == 0x00);
static_assert(sizeof(RenderManagerLinkedNode) == 0x04);

// Layout verified from the STemplet loader at 0x00418F30 and the dynamic
// SLP constructor at 0x004DB010.
struct TerrainTemplate {
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t originX;
    std::uint32_t originY;
    std::uint32_t pixelDataSize;
    std::uint32_t *firstTable;
    std::uint32_t *secondTable;
};

static_assert(offsetof(TerrainTemplate, width) == 0x00);
static_assert(offsetof(TerrainTemplate, height) == 0x04);
static_assert(offsetof(TerrainTemplate, originX) == 0x08);
static_assert(offsetof(TerrainTemplate, originY) == 0x0c);
static_assert(offsetof(TerrainTemplate, pixelDataSize) == 0x10);
static_assert(offsetof(TerrainTemplate, firstTable) == 0x14);
static_assert(offsetof(TerrainTemplate, secondTable) == 0x18);
static_assert(sizeof(TerrainTemplate) == 0x1c);

// Layout verified from the constructor at 0x004DB010, the destructor at
// 0x004DB110, and the frame cleanup helper at 0x004DC160.
struct DynamicSlpFrame {
    std::uint8_t padding000[0x0c];
    void *resource00c;
    void *resource010;
};

static_assert(offsetof(DynamicSlpFrame, resource00c) == 0x0c);
static_assert(offsetof(DynamicSlpFrame, resource010) == 0x10);
static_assert(sizeof(DynamicSlpFrame) == 0x14);

struct DynamicSlp {
    std::uint32_t format;
    std::uint32_t allocationSize;
    DynamicSlpFrame **frameArray;
    std::uint8_t *allocation;
    std::uint32_t *frameTable;
    bool isValid;
    std::uint8_t padding115[3];
    std::int32_t frameCount;

    DynamicSlp *ConstructFromTerrainTemplate(const TerrainTemplate &templateDescriptor);
    bool DestroyFrameAt(std::uint32_t index);
    void Destroy();
};

static_assert(offsetof(DynamicSlp, format) == 0x00);
static_assert(offsetof(DynamicSlp, allocationSize) == 0x04);
static_assert(offsetof(DynamicSlp, frameArray) == 0x08);
static_assert(offsetof(DynamicSlp, allocation) == 0x0c);
static_assert(offsetof(DynamicSlp, frameTable) == 0x10);
static_assert(offsetof(DynamicSlp, isValid) == 0x14);
static_assert(offsetof(DynamicSlp, frameCount) == 0x18);
static_assert(sizeof(DynamicSlp) == 0x1c);

struct RenderSupportObject;
// Layout verified from the constructor at 0x00422EF0 and the destructor at
// 0x00422FC0. The field names for the still-packed middle region remain
// positional until those routines are reconstructed.
struct TerrainLayer {
    void **primaryArray;
    void **secondaryArray;
    std::int32_t elementCount;
    std::int32_t elementCapacity;
    std::uint8_t padding010[0x58 - 0x10];

    void **auxiliaryArray058;
    void **auxiliaryArray05C;
    void **auxiliaryArray060;
    std::uint8_t padding064[0x6C - 0x64];
    void **auxiliaryArray06C;
    std::uint8_t padding070[0x7C - 0x70];

    void Destroy();
};

static_assert(offsetof(TerrainLayer, primaryArray) == 0x00);
static_assert(offsetof(TerrainLayer, secondaryArray) == 0x04);
static_assert(offsetof(TerrainLayer, elementCount) == 0x08);
static_assert(offsetof(TerrainLayer, elementCapacity) == 0x0C);
static_assert(offsetof(TerrainLayer, auxiliaryArray058) == 0x58);
static_assert(offsetof(TerrainLayer, auxiliaryArray05C) == 0x5C);
static_assert(offsetof(TerrainLayer, auxiliaryArray060) == 0x60);
static_assert(offsetof(TerrainLayer, auxiliaryArray06C) == 0x6C);
static_assert(sizeof(TerrainLayer) == 0x7C);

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

// Layout verified from the 0x68-byte allocations in 0x0041A2B0, the constructor
// at 0x004D7010, the pointer-list release method at 0x004D6E30, and the
// destructor at 0x004D70F0. The middle regions remain positional.
struct RenderOwnedObject {
    void **primaryArray;
    void **secondaryArray;
    std::int32_t elementCount;
    std::int32_t elementCapacity;
    std::uint8_t padding010[0x3c - 0x10];

    void *allocatedArrays03C[5];
    std::uint8_t padding050[0x68 - 0x50];

    void ReleasePointerList();
    void Destroy();
};

static_assert(offsetof(RenderOwnedObject, primaryArray) == 0x00);
static_assert(offsetof(RenderOwnedObject, secondaryArray) == 0x04);
static_assert(offsetof(RenderOwnedObject, elementCount) == 0x08);
static_assert(offsetof(RenderOwnedObject, allocatedArrays03C) == 0x3C);
static_assert(sizeof(RenderOwnedObject) == 0x68);

struct DoublyLinkedObjectList;
struct DoublyLinkedObjectNode;

// Common base shared by the objects that call 0x00438F30 and receive
// 0x00560F60. The geometry fields are verified by 0x005611E0: +0x0C is left,
// +0x10 is top, +0x14 is width, and +0x18 is height. 0x00560600 compares the
// +0x1C value in two-byte steps, so it is a 16-bit-code-unit name pointer.
struct SharedBaseObject {
    void *vtablePointer;
    SharedBaseObject *field004;
    void *field008;

    std::int32_t left;
    std::int32_t top;
    std::int32_t width;
    std::int32_t height;
    const char16_t *sharedBaseName;
    const void *primaryRenderTarget;
    std::uint8_t padding024[0x34 - 0x24];

    void *field034;
    std::uint32_t field038;
    void *field03C;
    DoublyLinkedObjectList *linkedObjectList040;
    std::uint8_t padding044[0x54 - 0x44];

    DoublyLinkedObjectNode *linkedObjectNode054;
    void *field058;
    std::uint8_t padding05c[0x68 - 0x5c];

    void *capturedInput068;
    std::uint8_t padding06c[0x8c - 0x6c];

    void *gdiObject08C;
    std::uint8_t padding090[0xf8 - 0x90];

    const char16_t *GetSharedBaseName() const;
    void ReleaseCapturedInput();
    void SharedBaseDeletingDestroyCallback(std::uint32_t flags) const;
    void SharedBaseActivationCallback(std::uint32_t state) const;
    void SharedBaseNotificationCallback(std::uint32_t argument) const;
    void Destroy();
};

static_assert(offsetof(SharedBaseObject, vtablePointer) == 0x00);
static_assert(offsetof(SharedBaseObject, field004) == 0x04);
static_assert(offsetof(SharedBaseObject, field008) == 0x08);
static_assert(offsetof(SharedBaseObject, left) == 0x0C);
static_assert(offsetof(SharedBaseObject, top) == 0x10);
static_assert(offsetof(SharedBaseObject, width) == 0x14);
static_assert(offsetof(SharedBaseObject, height) == 0x18);
static_assert(offsetof(SharedBaseObject, sharedBaseName) == 0x1C);
static_assert(offsetof(SharedBaseObject, primaryRenderTarget) == 0x20);
static_assert(offsetof(SharedBaseObject, field034) == 0x34);
static_assert(offsetof(SharedBaseObject, field038) == 0x38);
static_assert(offsetof(SharedBaseObject, field03C) == 0x3C);
static_assert(offsetof(SharedBaseObject, linkedObjectList040) == 0x40);
static_assert(offsetof(SharedBaseObject, linkedObjectNode054) == 0x54);
static_assert(offsetof(SharedBaseObject, field058) == 0x58);
static_assert(offsetof(SharedBaseObject, capturedInput068) == 0x68);
static_assert(offsetof(SharedBaseObject, gdiObject08C) == 0x8C);
static_assert(sizeof(SharedBaseObject) == 0xF8);

// Circular list node used by the shared-base registry searches. 0x00560600
// reads the referenced object from +0x00 and walks +0x04 and +0x08.
struct SharedBaseRegistryNode {
    SharedBaseObject *object;
    SharedBaseRegistryNode *previous;
    SharedBaseRegistryNode *next;
};

static_assert(offsetof(SharedBaseRegistryNode, object) == 0x00);
static_assert(offsetof(SharedBaseRegistryNode, previous) == 0x04);
static_assert(offsetof(SharedBaseRegistryNode, next) == 0x08);
static_assert(sizeof(SharedBaseRegistryNode) == 0x0C);

// Owner/registry layout used by 0x00560290 and 0x005602E0. 0x00560290
// decrements +0x18 and removes a node after the sentinel at +0x14.
// 0x005602E0 conditionally clears the five object references at +0x04,
// +0x08, +0x0C, +0x10, and +0x1C without changing the sentinel or count.
struct SharedBaseRegistry {
    void *vtablePointer;
    SharedBaseObject *reference004;
    SharedBaseObject *reference008;
    SharedBaseObject *reference00C;
    SharedBaseObject *reference010;
    SharedBaseRegistryNode *sentinel014;
    std::int32_t nodeCount018;
    SharedBaseObject *reference01C;

    void ClearReferencesToObject(SharedBaseObject *object);
    void *GetActiveObject() const;
    void SetActiveObject(SharedBaseObject *object);
    std::int32_t ContainsObject(const SharedBaseObject *object) const;
    std::int32_t RemoveNodeByName(const char16_t *name);
    std::int32_t SelectObjectByName(const char16_t *name, void *postSelection);
    void SelectObject(SharedBaseObject *object, void *postSelection);
    void RefreshObjectSelection();
    std::int32_t DeleteObjectByName(const char16_t *name);
    SharedBaseRegistryNode *FindNodeByName(const char16_t *name) const;
    SharedBaseObject *FindObjectByName(const char16_t *name) const;
};

static_assert(offsetof(SharedBaseRegistry, reference004) == 0x04);
static_assert(offsetof(SharedBaseRegistry, reference008) == 0x08);
static_assert(offsetof(SharedBaseRegistry, reference00C) == 0x0C);
static_assert(offsetof(SharedBaseRegistry, reference010) == 0x10);
static_assert(offsetof(SharedBaseRegistry, sentinel014) == 0x14);
static_assert(offsetof(SharedBaseRegistry, nodeCount018) == 0x18);
static_assert(offsetof(SharedBaseRegistry, reference01C) == 0x1C);
static_assert(sizeof(SharedBaseRegistry) == 0x20);

// Nullable-terminator linked node used by 0x00561180. The node stores an
// object at +0x00 and links at +0x04 and +0x08.
struct DoublyLinkedObjectNode {
    void *object;
    DoublyLinkedObjectNode *previous;
    DoublyLinkedObjectNode *next;
};

static_assert(offsetof(DoublyLinkedObjectNode, object) == 0x00);
static_assert(offsetof(DoublyLinkedObjectNode, previous) == 0x04);
static_assert(offsetof(DoublyLinkedObjectNode, next) == 0x08);
static_assert(sizeof(DoublyLinkedObjectNode) == 0x0C);

// Polymorphic owner layout used by 0x00561180 and 0x00560F60. The first
// eight virtual methods occupy vtable slots +0x00 through +0x1C. Method020
// occupies slot +0x20 and receives the cleanup notification argument.
struct DoublyLinkedObjectOwner {
    virtual void Method000() {}
    virtual void Method004() {}
    virtual void Method008() {}
    virtual void Method00C() {}
    virtual void Method010() {}
    virtual void Method014() {}
    virtual void Method018() {}
    virtual void Method01C() {}
    virtual void Method020(std::uint32_t argument) = 0;
};

static_assert(sizeof(DoublyLinkedObjectOwner) == 0x04);

// Concrete linked-list object sharing the owner prefix. 0x00561180 accesses
// the object reference at +0x3C and node links at +0x58 and +0x5C.
struct DoublyLinkedObjectList : DoublyLinkedObjectOwner {
    std::uint8_t padding004[0x3C - sizeof(DoublyLinkedObjectOwner)];
    void *objectReference03C;
    std::uint8_t padding040[0x58 - 0x40];
    DoublyLinkedObjectNode *first058;
    DoublyLinkedObjectNode *last05C;

    void DetachNode(DoublyLinkedObjectNode *node);
    void Method020(std::uint32_t argument) override;
};

static_assert(offsetof(DoublyLinkedObjectList, objectReference03C) == 0x3C);
static_assert(offsetof(DoublyLinkedObjectList, first058) == 0x58);
static_assert(offsetof(DoublyLinkedObjectList, last05C) == 0x5C);
static_assert(sizeof(DoublyLinkedObjectList) == 0x60);

// Layout verified from 0x004187F0 and 0x00418810. The vtable slot is
// written explicitly because the target scalar destructor first installs
// 0x00635F84, and its two calls to the shared-base cleanup leave 0x00642A90.
struct RenderManager : SharedBaseObject {
    std::uint8_t padding0F8[0x110 - sizeof(SharedBaseObject)];
    RenderSupportObject *renderSupportObject;
    std::uint8_t padding114[0x15c - 0x114];

    // 0x00418A10 stores a stock GDI object, a created pen, a helper result,
    // and the dynamic SLP constructed from g_wtr.slp.
    void *stockGdiObject;
    void *createdPen;
    void *resource0164;
    DynamicSlp *waterAnimationSlp;
    std::uint8_t padding16c[0x18c - 0x16c];

    // 0x00418810 destroys these three 0x68-byte objects through 0x004D70F0
    // and then releases their storage through 0x006137BE.
    RenderOwnedObject *ownedObject018c;
    RenderOwnedObject *ownedObject0190;
    RenderOwnedObject *ownedObject0194;
    void *tileEdgeData;
    void *blockEdgeData;
    std::uint8_t padding1a0[0x1b4 - 0x1a0];
    std::uint8_t edgeTransitionTable[0x100];
    std::uint8_t padding2b4[0x2dc - 0x2b4];

    void *release02dc;
    std::uint8_t padding2e0[0x2e4 - 0x2e0];

    std::uint32_t terrainField2E4;
    std::uint32_t terrainField2E8;
    std::uint8_t padding2ec[0x2f0 - 0x2ec];

    void *release02f0;
    std::uint8_t padding2f4[0x310 - 0x2f4];

    // 0x00418A10 allocates five arrays as calloc(0x40, 0x14), and
    // 0x00418810 releases all five through 0x006139B4.
    void *allocatedArrays310[5];
    std::uint8_t padding324[0x338 - 0x324];

    std::uint32_t fullMapMode;
    GraphicSurface *fullMapSurface;
    const RenderDimensions *dimensions;
    GraphicSurface *terrainSurface;
    std::uint8_t padding348[0x34c - 0x348];
    void *release034c;
    std::uint8_t padding350[0x354 - 0x350];

    TerrainLayer *terrainLayerPrimary;
    TerrainLayer *terrainLayerSecondary;
    std::uint8_t padding35c[0x374 - 0x35c];

    // 0x00421D00 drains this singly linked chain and clears the head field.
    RenderManagerLinkedNode *nodeChain374;
    void *release378;
    std::uint8_t padding37c[0x384 - 0x37c];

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
    DynamicSlp *renderAssetObject;

    void Destroy();
    RenderManager *DeletingDestroy(std::uint32_t flags);
    void DrainAndClearNodeChain();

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

static_assert(offsetof(RenderManager, vtablePointer) == 0x000);
static_assert(offsetof(RenderManager, left) == 0x0C);
static_assert(offsetof(RenderManager, top) == 0x10);
static_assert(offsetof(RenderManager, width) == 0x14);
static_assert(offsetof(RenderManager, height) == 0x18);
static_assert(offsetof(RenderManager, sharedBaseName) == 0x1C);
static_assert(offsetof(RenderManager, primaryRenderTarget) == 0x20);
static_assert(offsetof(RenderManager, renderSupportObject) == 0x110);
static_assert(offsetof(RenderManager, stockGdiObject) == 0x15c);
static_assert(offsetof(RenderManager, createdPen) == 0x160);
static_assert(offsetof(RenderManager, resource0164) == 0x164);
static_assert(offsetof(RenderManager, waterAnimationSlp) == 0x168);
static_assert(offsetof(RenderManager, ownedObject018c) == 0x18c);
static_assert(offsetof(RenderManager, ownedObject0190) == 0x190);
static_assert(offsetof(RenderManager, ownedObject0194) == 0x194);
static_assert(offsetof(RenderManager, tileEdgeData) == 0x198);
static_assert(offsetof(RenderManager, blockEdgeData) == 0x19c);
static_assert(offsetof(RenderManager, edgeTransitionTable) == 0x1b4);
static_assert(offsetof(RenderManager, release02dc) == 0x2dc);
static_assert(offsetof(RenderManager, terrainField2E4) == 0x2e4);
static_assert(offsetof(RenderManager, terrainField2E8) == 0x2e8);
static_assert(offsetof(RenderManager, release02f0) == 0x2f0);
static_assert(offsetof(RenderManager, allocatedArrays310) == 0x310);
static_assert(offsetof(RenderManager, fullMapMode) == 0x338);
static_assert(offsetof(RenderManager, fullMapSurface) == 0x33c);
static_assert(offsetof(RenderManager, dimensions) == 0x340);
static_assert(offsetof(RenderManager, terrainSurface) == 0x344);
static_assert(offsetof(RenderManager, release034c) == 0x34c);
static_assert(offsetof(RenderManager, terrainLayerPrimary) == 0x354);
static_assert(offsetof(RenderManager, terrainLayerSecondary) == 0x358);
static_assert(offsetof(RenderManager, nodeChain374) == 0x374);
static_assert(offsetof(RenderManager, release378) == 0x378);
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
