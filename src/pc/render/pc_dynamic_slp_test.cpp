// Behavior test for the dynamically generated SLP constructor at 0x004DB010.

#include "render.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace {

constexpr int kMismatch = 2;
constexpr std::uint32_t kHeight = 7;
constexpr std::uint32_t kPixelDataSize = 123;
constexpr std::uint32_t kFirstTableSize = kHeight * 4;
constexpr std::uint32_t kSecondTableOffset = 0x40 + kFirstTableSize;
constexpr std::uint32_t kAllocationSize = 0x40 + kHeight * 8 + kPixelDataSize;

std::vector<std::uint32_t> allocationSizes;
std::uint8_t allocationStorage[0x1000];

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        std::exit(kMismatch);
    }
}

void VerifyLayoutContracts() {
    static_assert(sizeof(aoe2::pc::TerrainTemplate) == 0x1c);
    static_assert(offsetof(aoe2::pc::TerrainTemplate, width) == 0x00);
    static_assert(offsetof(aoe2::pc::TerrainTemplate, height) == 0x04);
    static_assert(offsetof(aoe2::pc::TerrainTemplate, originX) == 0x08);
    static_assert(offsetof(aoe2::pc::TerrainTemplate, originY) == 0x0c);
    static_assert(offsetof(aoe2::pc::TerrainTemplate, pixelDataSize) == 0x10);
    static_assert(offsetof(aoe2::pc::TerrainTemplate, firstTable) == 0x14);
    static_assert(offsetof(aoe2::pc::TerrainTemplate, secondTable) == 0x18);

    static_assert(sizeof(aoe2::pc::DynamicSlp) == 0x1c);
    static_assert(offsetof(aoe2::pc::DynamicSlp, format) == 0x00);
    static_assert(offsetof(aoe2::pc::DynamicSlp, allocationSize) == 0x04);
    static_assert(offsetof(aoe2::pc::DynamicSlp, frameArray) == 0x08);
    static_assert(offsetof(aoe2::pc::DynamicSlp, allocation) == 0x0c);
    static_assert(offsetof(aoe2::pc::DynamicSlp, frameTable) == 0x10);
    static_assert(offsetof(aoe2::pc::DynamicSlp, isValid) == 0x14);
    static_assert(offsetof(aoe2::pc::DynamicSlp, frameCount) == 0x18);
}

} // namespace

extern "C" void *AllocateMemory_006146C3(std::uint32_t size) {
    allocationSizes.push_back(size);
    Check(size == kAllocationSize, "dynamic SLP allocation size");
    std::memset(allocationStorage, 0xA5, sizeof(allocationStorage));
    return allocationStorage;
}

int main() {
    VerifyLayoutContracts();

    std::uint32_t firstTable[kHeight] = {0x1000, 0x1001, 0x1002, 0x1003, 0x1004, 0x1005, 0x1006};
    std::uint32_t secondTable[kHeight] = {0x2000, 0x2001, 0x2002, 0x2003, 0x2004, 0x2005, 0x2006};

    aoe2::pc::TerrainTemplate descriptor{};
    descriptor.width = 97;
    descriptor.height = kHeight;
    descriptor.originX = 11;
    descriptor.originY = 13;
    descriptor.pixelDataSize = kPixelDataSize;
    descriptor.firstTable = firstTable;
    descriptor.secondTable = secondTable;

    aoe2::pc::DynamicSlp dynamicSlp{};
    aoe2::pc::DynamicSlp *returned = dynamicSlp.ConstructFromTerrainTemplate(descriptor);

    Check(returned == &dynamicSlp, "constructor returns this");
    Check(allocationSizes.size() == 1, "constructor performs one allocation");
    Check(dynamicSlp.format == 1, "object format is one");
    Check(dynamicSlp.allocationSize == kAllocationSize, "object records allocation size");
    Check(dynamicSlp.frameArray == nullptr, "field +0x08 is null");
    Check(dynamicSlp.allocation == allocationStorage, "object records allocation");
    Check(dynamicSlp.frameTable == reinterpret_cast<std::uint32_t *>(allocationStorage + 0x20), "object records frame table");
    Check(dynamicSlp.isValid, "object is valid");
    Check(dynamicSlp.frameCount == 1, "object has one frame");

    const auto *base = reinterpret_cast<const std::uint8_t *>(dynamicSlp.allocation);
    const auto *header = reinterpret_cast<const std::uint32_t *>(dynamicSlp.allocation);

    Check(header[0] == 0x322e304eu, "dynamic SLP signature");
    Check(header[1] == 1, "dynamic SLP version");
    Check(std::memcmp(base + 8, "Dynamically GeneratedSLP", 24) == 0, "dynamic SLP header name");

    const auto *frames = reinterpret_cast<const std::uint32_t *>(dynamicSlp.frameTable);
    Check(frames[0] == kSecondTableOffset, "second table offset");
    Check(frames[1] == 0x40, "first table offset");
    Check(frames[2] == 0, "frame reserved field at +0x08");
    Check(frames[3] == 0, "frame reserved field at +0x0C");
    Check(frames[4] == descriptor.width, "frame width");
    Check(frames[5] == descriptor.height, "frame height");
    Check(frames[6] == descriptor.originX, "frame origin X");
    Check(frames[7] == descriptor.originY, "frame origin Y");

    const auto *storedFirstTable = reinterpret_cast<const std::uint32_t *>(base + 0x40);
    const auto *storedSecondTable = reinterpret_cast<const std::uint32_t *>(base + kSecondTableOffset);

    for (std::uint32_t row = 0; row < kHeight; ++row) {
        Check(storedFirstTable[row] == firstTable[row], "first terrain-template table");
        Check(storedSecondTable[row] == secondTable[row], "second terrain-template table");
    }

    bool pixelAreaIsUninitialized = true;
    const std::uint8_t *pixelArea = base + 0x40 + kHeight * 8;
    for (std::uint32_t index = 0; index < kPixelDataSize; ++index) {
        if (pixelArea[index] != 0xA5) {
            pixelAreaIsUninitialized = false;
            break;
        }
    }
    Check(pixelAreaIsUninitialized, "reserved pixel area is not initialized");

    std::cout << "PASS: dynamically generated SLP constructor 0x004DB010\n";
    return 0;
}
