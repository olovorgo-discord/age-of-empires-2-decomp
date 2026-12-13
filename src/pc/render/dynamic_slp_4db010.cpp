// Readable 1.0c image target range 0x004DB010 through 0x004DB104.
// The inventory symbol slot for this routine ends at 0x004DB110.
//
// This 32-bit thiscall constructor receives the first loaded STemplet block
// through its single stack argument. The block describes one terrain template
// and contains the width, height, origin, pixel storage size, and two runtime
// pointers to height-sized tables.
//
// The constructor allocates one continuous buffer through 0x006146C3. Its size
// is 0x40 bytes of header plus two height-sized tables plus the declared pixel
// storage size. The buffer starts with the four-byte signature 0x322E304E,
// format value one, and the 24-byte name "Dynamically GeneratedSLP".
//
// The frame table begins at buffer +0x20. Its first two words are the offsets
// of the second and first template tables. The next two words are zero. The
// remaining four words store the template width, height, origin X, and origin
// Y. The first and second tables are copied to buffer +0x40 and to the offset
// stored in frame-table word zero. The declared pixel storage area follows the
// two tables and is reserved without initialization.
//
// The DynamicSlp object is 0x1C bytes. It stores format one at +0x00, the
// complete allocation
// size at +0x04, null at +0x08, the allocation at +0x0C, the frame-table
// pointer at +0x10, true at +0x14, and frame count one at +0x18.
//
// Byte-equivalence verification is still pending.

#include "render.h"

#include <cstdint>
#include <cstring>

namespace aoe2::pc {

extern "C" void *AllocateMemory_006146C3(std::uint32_t size);

namespace {

constexpr std::uint32_t kDynamicSlpSignature = 0x322e304eu;
constexpr std::uint32_t kDynamicSlpFormat = 1;
constexpr std::uint32_t kDynamicSlpHeaderSize = 0x40;
constexpr std::uint32_t kDynamicSlpFrameTableOffset = 0x20;
constexpr std::uint32_t kDynamicSlpFirstTableOffset = 0x40;
constexpr std::uint32_t kDynamicSlpFrameCount = 1;
constexpr std::uint32_t kDynamicSlpNameSize = 24;

void StoreUInt32(std::uint8_t *bytes, std::uint32_t value) {
    std::memcpy(bytes, &value, sizeof(value));
}

} // namespace

DynamicSlp *DynamicSlp::ConstructFromTerrainTemplate(const TerrainTemplate &templateDescriptor) {
    const std::uint32_t tableBytes = templateDescriptor.height * 4;
    const std::uint32_t secondTableOffset = kDynamicSlpFirstTableOffset + tableBytes;
    allocationSize = kDynamicSlpHeaderSize + tableBytes * 2 + templateDescriptor.pixelDataSize;
    // The original does not check this allocation result.
    allocation = static_cast<std::uint8_t *>(AllocateMemory_006146C3(allocationSize));
    frameTable = reinterpret_cast<std::uint32_t *>(allocation + kDynamicSlpFrameTableOffset);
    format = kDynamicSlpFormat;
    frameArray = nullptr;
    isValid = true;
    frameCount = kDynamicSlpFrameCount;

    StoreUInt32(allocation, kDynamicSlpSignature);
    StoreUInt32(allocation + 4, kDynamicSlpFormat);
    std::memcpy(allocation + 8, "Dynamically GeneratedSLP", kDynamicSlpNameSize);

    frameTable[0] = secondTableOffset;
    frameTable[1] = kDynamicSlpFirstTableOffset;
    frameTable[2] = 0;
    frameTable[3] = 0;
    frameTable[4] = templateDescriptor.width;
    frameTable[5] = templateDescriptor.height;
    frameTable[6] = templateDescriptor.originX;
    frameTable[7] = templateDescriptor.originY;

    if (tableBytes != 0) {
        std::memcpy(allocation + kDynamicSlpFirstTableOffset, templateDescriptor.firstTable, tableBytes);
        std::memcpy(allocation + secondTableOffset, templateDescriptor.secondTable, tableBytes);
    }

    return this;
}

} // namespace aoe2::pc
