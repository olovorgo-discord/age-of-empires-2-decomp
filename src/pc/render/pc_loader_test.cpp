// Behavior test for the PC-native render-data loader at 0x00418F30.
//
// The fixture deliberately differs from retail asset sizes. It preserves the
// observable format contracts while keeping the test fast and deterministic.

#include "binary_file_reader.h"
#include "render.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iterator>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include <windows.h>

namespace {

struct Allocation {
    void *pointer;
    std::uint32_t size;
};

std::vector<Allocation> allocationRecords;
std::vector<void *> freedPointers;
std::vector<std::uint32_t> allocationSizes;
std::vector<Allocation> dynamicSlpAllocations;

void *expectedDynamicSlpAllocation = nullptr;

extern "C" void *AllocateMemory_006137B0(std::uint32_t size) {
    void *pointer = std::malloc(size == 0 ? 1 : size);
    if (pointer == nullptr) {
        std::abort();
    }

    allocationRecords.push_back({pointer, size});
    allocationSizes.push_back(size);
    return pointer;
}

extern "C" void FreeMemory_006137BE(void *pointer) {
    if (pointer == nullptr) {
        return;
    }
    freedPointers.push_back(pointer);
    std::free(pointer);
}

extern "C" void *AllocateMemory_006146C3(std::uint32_t size) {
    void *pointer = std::malloc(size == 0 ? 1 : size);
    if (pointer == nullptr) {
        std::abort();
    }

    dynamicSlpAllocations.push_back({pointer, size});
    expectedDynamicSlpAllocation = pointer;
    return pointer;
}

constexpr int kMismatch = 2;

[[noreturn]] void Fail(const char *expression, const char *detail = nullptr, unsigned long value = 0) {
    std::cerr << "FAIL: " << expression;
    if (detail != nullptr) {
        std::cerr << " (" << detail << ", value 0x" << std::hex << value << std::dec << ")";
    }
    std::cerr << '\n';
    std::exit(kMismatch);
}

#define REQUIRE(expression)                                                                                                                          \
    do {                                                                                                                                             \
        if (!(expression)) {                                                                                                                         \
            Fail(#expression);                                                                                                                       \
        }                                                                                                                                            \
    } while (false)

void AppendUInt32(std::vector<std::uint8_t> &data, std::uint32_t value) {
    data.push_back(static_cast<std::uint8_t>(value));
    data.push_back(static_cast<std::uint8_t>(value >> 8));
    data.push_back(static_cast<std::uint8_t>(value >> 16));
    data.push_back(static_cast<std::uint8_t>(value >> 24));
}

std::vector<std::uint8_t> SizedBlock(const std::vector<std::uint8_t> &payload) {
    std::vector<std::uint8_t> block;
    AppendUInt32(block, static_cast<std::uint32_t>(payload.size()));
    block.insert(block.end(), payload.begin(), payload.end());
    return block;
}

void AppendBlock(std::vector<std::uint8_t> &data, const std::vector<std::uint8_t> &payload) {
    const std::vector<std::uint8_t> block = SizedBlock(payload);
    data.insert(data.end(), block.begin(), block.end());
}

HANDLE CreateFixtureFile(const char *fileName, const std::vector<std::uint8_t> &contents) {
    const HANDLE file = CreateFileA(fileName, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        Fail("CreateFileA", fileName, GetLastError());
    }

    std::uint32_t offset = 0;
    while (offset < contents.size()) {
        const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(0x10000, contents.size() - offset));
        DWORD written = 0;
        if (!WriteFile(file, contents.data() + offset, chunk, &written, nullptr) || written != chunk) {
            Fail("WriteFile", fileName, GetLastError());
        }
        offset += chunk;
    }

    if (!CloseHandle(file)) {
        Fail("CloseHandle", fileName, GetLastError());
    }
    return nullptr;
}

class TempDataDirectory {
  public:
    TempDataDirectory() {
        if (!CreateDirectoryA("DATA", nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
            Fail("CreateDirectoryA(\"DATA\")");
        }
    }

    ~TempDataDirectory() {
        Remove();
    }

    void Write(const char *fileName, const std::vector<std::uint8_t> &contents) {
        fileNames_.push_back(fileName);
        CreateFixtureFile(fileName, contents);
    }

    void Remove() {
        if (removed_) {
            return;
        }

        for (auto iterator = fileNames_.rbegin(); iterator != fileNames_.rend(); ++iterator) {
            if (!DeleteFileA(iterator->c_str())) {
                Fail("DeleteFileA", iterator->c_str(), GetLastError());
            }
        }
        fileNames_.clear();
        removed_ = true;

        // Ignore RemoveDirectoryA failures here. The next test run recreates
        // the directory, and throwing from this destructor would mask the
        // actual assertion that failed.
    }

  private:
    std::vector<std::string> fileNames_;
    bool removed_ = false;
};

std::vector<std::uint8_t> MakeViewIcmData() {
    std::vector<std::uint8_t> data(10 * 0x8000);
    for (std::size_t block = 0; block < 10; ++block) {
        std::fill_n(data.begin() + static_cast<std::ptrdiff_t>(block * 0x8000), 0x8000, static_cast<std::uint8_t>(0x40 + block));
    }
    return data;
}

std::vector<std::uint8_t> MakeTerrainTemplateData() {
    std::vector<std::uint8_t> data;
    for (std::uint32_t index = 0; index < 17; ++index) {
        std::vector<std::uint8_t> payload(0x1c);
        payload[0x00] = static_cast<std::uint8_t>(0x61 + index);
        payload[0x14] = static_cast<std::uint8_t>(0x10 + index);
        payload[0x18] = static_cast<std::uint8_t>(0x20 + index);
        AppendBlock(data, payload);
    }
    return data;
}

std::vector<std::uint8_t> MakeIndexedSizedData(std::size_t blockCount, std::uint32_t markerBase) {
    std::vector<std::uint8_t> data;
    for (std::size_t index = 0; index < blockCount; ++index) {
        std::vector<std::uint8_t> payload(4);
        payload[0] = static_cast<std::uint8_t>(markerBase + index);
        payload[1] = static_cast<std::uint8_t>((markerBase + index) >> 8);
        AppendBlock(data, payload);
    }
    return data;
}

std::vector<std::uint8_t> MakeBlendData() {
    std::vector<std::uint8_t> data;
    AppendUInt32(data, 9);
    AppendUInt32(data, 31);

    for (std::uint32_t group = 0; group < 9; ++group) {
        const std::uint32_t layerCount = group == 0 ? 2 : 1;
        AppendUInt32(data, layerCount);

        for (std::uint32_t layer = 0; layer < 31; ++layer) {
            const bool active = group == 0 && (layer == 0 || layer == 2);
            data.push_back(active ? static_cast<std::uint8_t>(layer + 1) : 0);
        }

        if (group == 0) {
            AppendUInt32(data, 0xDEADBEEF);
            AppendUInt32(data, 0x12345678);

            const std::uint8_t rowZero[2] = {0xAA, 0xBB};
            const std::uint8_t rowTwo[2] = {0xCC, 0xDD};
            data.insert(data.end(), rowZero, rowZero + 2);
            data.insert(data.end(), rowTwo, rowTwo + 2);
        } else {
            AppendUInt32(data, 0x1000 + group);
        }
    }

    return data;
}

void VerifyLayoutContracts() {
    static_assert(offsetof(aoe2::pc::BlendGroup, layerCount) == 0x00, "BlendGroup layer count must be at +0x00");
    static_assert(offsetof(aoe2::pc::BlendGroup, layerTable) == 0x04, "BlendGroup layer table must be at +0x04");
    static_assert(offsetof(aoe2::pc::BlendGroup, layerRows) == 0x08, "BlendGroup rows must begin at +0x08");
    static_assert(offsetof(aoe2::pc::BlendGroup, activeLayers) == 0x84, "BlendGroup active flags must begin at +0x84");
    static_assert(sizeof(aoe2::pc::BlendGroup) == 0xA4, "BlendGroup must occupy 0xA4 bytes");

    static_assert(offsetof(aoe2::pc::RenderManager, viewIcmMaps) == 0x384, "RenderManager view ICM maps must be at +0x384");
    static_assert(offsetof(aoe2::pc::RenderManager, terrainTemplates) == 0x3AC, "RenderManager terrain templates must be at +0x3AC");
    static_assert(offsetof(aoe2::pc::RenderManager, filterMapBlocks) == 0x3F0, "RenderManager filter blocks must be at +0x3F0");
    static_assert(offsetof(aoe2::pc::RenderManager, loqMapBlocks) == 0x434, "RenderManager LOQ blocks must be at +0x434");
    static_assert(offsetof(aoe2::pc::RenderManager, lightMapBlocks) == 0x478, "RenderManager light blocks must be at +0x478");
    static_assert(offsetof(aoe2::pc::RenderManager, patternMaskBlocks) == 0x4C0, "RenderManager pattern blocks must be at +0x4C0");
    static_assert(offsetof(aoe2::pc::RenderManager, blendGroups) == 0x560, "RenderManager blend groups must be at +0x560");
    static_assert(offsetof(aoe2::pc::RenderManager, blendCoordinates) == 0xB24, "RenderManager blend coordinates must be at +0xB24");
    static_assert(offsetof(aoe2::pc::RenderManager, blendMaskTable) == 0xBE8, "RenderManager blend masks must be at +0xBE8");
    static_assert(offsetof(aoe2::pc::RenderManager, blendCombinationTable) == 0xBEC, "RenderManager combinations must be at +0xBEC");
    static_assert(offsetof(aoe2::pc::RenderManager, renderAssetObject) == 0xBF0, "RenderManager render asset must be at +0xBF0");
}

} // namespace

extern "C" std::uint32_t RenderDataLoadedFlag_00683CC0 = 0;
extern "C" void *RenderDataTablePointer_00683C80 = nullptr;

int main() {
    VerifyLayoutContracts();

    TempDataDirectory dataDirectory;
    dataDirectory.Write("DATA\\VIEW_ICM.DAT", MakeViewIcmData());
    dataDirectory.Write("DATA\\STEMPLET.DAT", MakeTerrainTemplateData());
    dataDirectory.Write("DATA\\FilterMaps.dat", MakeIndexedSizedData(17, 0x100));
    dataDirectory.Write("DATA\\LightMaps.dat", MakeIndexedSizedData(18, 0x200));
    dataDirectory.Write("DATA\\PatternMasks.dat", MakeIndexedSizedData(40, 0x300));
    dataDirectory.Write("DATA\\blendomatic.dat", MakeBlendData());
    dataDirectory.Write("DATA\\LoqMaps.dat", MakeIndexedSizedData(17, 0x400));

    RenderDataLoadedFlag_00683CC0 = 0;
    RenderDataTablePointer_00683C80 = nullptr;

    REQUIRE(GetFileAttributesA("DATA\\VIEW_ICM.DAT") != INVALID_FILE_ATTRIBUTES);

    aoe2::pc::BinaryFileReader probeReader("DATA\\VIEW_ICM.DAT");
    if (!probeReader.Open()) {
        std::cerr << "probe reader failed: " << probeReader.path() << ", error " << GetLastError() << '\n';
    }
    REQUIRE(probeReader.isOpen());
    REQUIRE(probeReader.Close());

    aoe2::pc::RenderManager manager{};
    manager.LoadRenderData();

    if (allocationSizes.size() != 134) {
        std::cerr << "allocation count: " << allocationSizes.size() << "\n";
        std::cerr << "allocation sizes:";
        for (const std::uint32_t size : allocationSizes) {
            std::cerr << " 0x" << std::hex << size << std::dec;
        }
        std::cerr << '\n';
    }
    REQUIRE(allocationSizes.size() == 134);
    REQUIRE(allocationSizes[0] == 0x110);
    for (std::size_t index = 1; index <= 10; ++index) {
        REQUIRE(allocationSizes[index] == 0x8000);
    }
    for (std::size_t index = 11; index <= 27; ++index) {
        REQUIRE(allocationSizes[index] == 0x1c);
    }
    for (std::size_t index = 28; index <= 44; ++index) {
        REQUIRE(allocationSizes[index] == 4);
    }
    for (std::size_t index = 45; index <= 62; ++index) {
        REQUIRE(allocationSizes[index] == 4);
    }
    for (std::size_t index = 63; index <= 102; ++index) {
        REQUIRE(allocationSizes[index] == 4);
    }

    REQUIRE(allocationSizes[103] == 8);
    REQUIRE(allocationSizes[104] == 2);
    REQUIRE(allocationSizes[105] == 2);
    for (std::size_t index = 106; index <= 113; ++index) {
        REQUIRE(allocationSizes[index] == 4);
    }
    for (std::size_t index = 114; index <= 130; ++index) {
        REQUIRE(allocationSizes[index] == 4);
    }
    REQUIRE(allocationSizes[131] == 0x400);
    REQUIRE(allocationSizes[132] == 0x400);
    REQUIRE(allocationSizes[133] == 0x1c);

    for (std::size_t index = 0; index < 10; ++index) {
        REQUIRE(manager.viewIcmMaps[index] == allocationRecords[index + 1].pointer);
        const auto *bytes = static_cast<const std::uint8_t *>(manager.viewIcmMaps[index]);
        REQUIRE(bytes[0] == static_cast<std::uint8_t>(0x40 + index));
        REQUIRE(bytes[0x7fff] == static_cast<std::uint8_t>(0x40 + index));
    }

    for (std::uint32_t index = 0; index < 17; ++index) {
        auto *block = static_cast<std::uint8_t *>(manager.terrainTemplates[index]);
        REQUIRE(block != nullptr);
        REQUIRE(block[0] == static_cast<std::uint8_t>(0x61 + index));

        auto &rebased14 = *reinterpret_cast<std::uintptr_t *>(block + 0x14);
        auto &rebased18 = *reinterpret_cast<std::uintptr_t *>(block + 0x18);
        REQUIRE(rebased14 == reinterpret_cast<std::uintptr_t>(block) + 0x10 + index);
        REQUIRE(rebased18 == reinterpret_cast<std::uintptr_t>(block) + 0x20 + index);
    }

    for (std::uint32_t index = 0; index < 17; ++index) {
        REQUIRE(manager.filterMapBlocks[index] == allocationRecords[28 + index].pointer);
    }
    for (std::uint32_t index = 0; index < 18; ++index) {
        REQUIRE(manager.lightMapBlocks[index] == allocationRecords[45 + index].pointer);
    }
    for (std::uint32_t index = 0; index < 40; ++index) {
        REQUIRE(manager.patternMaskBlocks[index] == allocationRecords[63 + index].pointer);
    }
    for (std::uint32_t index = 0; index < 17; ++index) {
        REQUIRE(manager.loqMapBlocks[index] == allocationRecords[114 + index].pointer);
    }

    REQUIRE(manager.blendGroups[0].layerCount == 2);
    REQUIRE(manager.blendGroups[0].layerTable == allocationRecords[103].pointer);
    REQUIRE(reinterpret_cast<const std::uint32_t *>(manager.blendGroups[0].layerTable)[0] == 0xDEADBEEF);
    REQUIRE(reinterpret_cast<const std::uint32_t *>(manager.blendGroups[0].layerTable)[1] == 0x12345678);
    REQUIRE(manager.blendGroups[0].layerRows[0] == allocationRecords[104].pointer);
    REQUIRE(manager.blendGroups[0].layerRows[1] == nullptr);
    REQUIRE(manager.blendGroups[0].layerRows[2] == allocationRecords[105].pointer);
    REQUIRE(static_cast<const std::uint8_t *>(manager.blendGroups[0].layerRows[0])[0] == 0xAA);
    REQUIRE(static_cast<const std::uint8_t *>(manager.blendGroups[0].layerRows[0])[1] == 0xBB);
    REQUIRE(static_cast<const std::uint8_t *>(manager.blendGroups[0].layerRows[2])[0] == 0xCC);
    REQUIRE(static_cast<const std::uint8_t *>(manager.blendGroups[0].layerRows[2])[1] == 0xDD);
    REQUIRE(manager.blendGroups[0].activeLayers[0] == 1);
    REQUIRE(manager.blendGroups[0].activeLayers[1] == 0);
    REQUIRE(manager.blendGroups[0].activeLayers[2] == 1);
    REQUIRE(std::all_of(manager.blendGroups[0].activeLayers + 3, manager.blendGroups[0].activeLayers + 31,
                        [](std::uint8_t value) { return value == 0; }));

    for (std::uint32_t group = 1; group < 9; ++group) {
        REQUIRE(manager.blendGroups[group].layerCount == 1);
        REQUIRE(manager.blendGroups[group].layerTable == allocationRecords[105 + group].pointer);
        REQUIRE(reinterpret_cast<const std::uint32_t *>(manager.blendGroups[group].layerTable)[0] == 0x1000 + group);
        REQUIRE(std::all_of(std::begin(manager.blendGroups[group].layerRows), std::end(manager.blendGroups[group].layerRows),
                            [](void *pointer) { return pointer == nullptr; }));
    }

    for (std::size_t index = 0; index < 25; ++index) {
        REQUIRE(manager.blendCoordinates[index] == static_cast<std::uint32_t>(1 + index * 4));
        REQUIRE(manager.blendCoordinates[48 - index] == static_cast<std::uint32_t>(1 + index * 4));
    }
    REQUIRE(manager.blendCoordinates[24] == 97);

    REQUIRE(manager.blendMaskTable == allocationRecords[131].pointer);
    REQUIRE(manager.blendCombinationTable == reinterpret_cast<std::uint8_t (*)[4]>(allocationRecords[132].pointer));
    REQUIRE(manager.blendMaskTable[0x00] == 0);
    REQUIRE(manager.blendMaskTable[0x01] == (1u << 0x13));
    REQUIRE(manager.blendMaskTable[0x37] == (1u << 0x17));
    REQUIRE(manager.blendCombinationTable[0x00][0] == 0xff);
    REQUIRE(manager.blendCombinationTable[0x01][0] == 0x13);
    REQUIRE(manager.blendCombinationTable[0x01][1] == 0xff);

    REQUIRE(dynamicSlpAllocations.size() == 1);
    REQUIRE(dynamicSlpAllocations[0].size == 0x40);
    REQUIRE(manager.renderAssetObject == allocationRecords[133].pointer);

    auto *renderAsset = static_cast<aoe2::pc::DynamicSlp *>(manager.renderAssetObject);
    REQUIRE(renderAsset->format == 1);
    REQUIRE(renderAsset->allocationSize == 0x40);
    REQUIRE(renderAsset->frameArray == nullptr);
    REQUIRE(renderAsset->allocation == expectedDynamicSlpAllocation);
    REQUIRE(renderAsset->frameTable == reinterpret_cast<std::uint32_t *>(static_cast<std::uint8_t *>(expectedDynamicSlpAllocation) + 0x20));
    REQUIRE(renderAsset->isValid);
    REQUIRE(renderAsset->frameCount == 1);

    const auto *dynamicSlpHeader = reinterpret_cast<const std::uint32_t *>(renderAsset->allocation);
    REQUIRE(dynamicSlpHeader[0] == 0x322e304eu);
    REQUIRE(dynamicSlpHeader[1] == 1);
    REQUIRE(std::memcmp(static_cast<std::uint8_t *>(renderAsset->allocation) + 8, "Dynamically GeneratedSLP", 24) == 0);
    REQUIRE(renderAsset->frameTable[0] == 0x40);
    REQUIRE(renderAsset->frameTable[1] == 0x40);
    REQUIRE(renderAsset->frameTable[2] == 0);
    REQUIRE(renderAsset->frameTable[3] == 0);
    REQUIRE(renderAsset->frameTable[4] == 0x61);
    REQUIRE(renderAsset->frameTable[5] == 0);
    REQUIRE(renderAsset->frameTable[6] == 0);
    REQUIRE(renderAsset->frameTable[7] == 0);

    REQUIRE(RenderDataLoadedFlag_00683CC0 == 1);
    REQUIRE(RenderDataTablePointer_00683C80 == manager.viewIcmMaps);
    REQUIRE(freedPointers.size() == 1);
    REQUIRE(freedPointers[0] == allocationRecords[0].pointer);

    dataDirectory.Remove();
    allocationRecords.clear();
    freedPointers.clear();
    allocationSizes.clear();
    dynamicSlpAllocations.clear();
    std::free(expectedDynamicSlpAllocation);
    expectedDynamicSlpAllocation = nullptr;
    RenderDataLoadedFlag_00683CC0 = 0;
    RenderDataTablePointer_00683C80 = nullptr;

    aoe2::pc::RenderManager failureManager{};
    failureManager.LoadRenderData();
    REQUIRE(allocationSizes.size() == 1);
    REQUIRE(allocationSizes[0] == 0x110);
    REQUIRE(freedPointers.size() == 1);
    REQUIRE(freedPointers[0] == allocationRecords[0].pointer);
    REQUIRE(RenderDataLoadedFlag_00683CC0 == 0);
    REQUIRE(RenderDataTablePointer_00683C80 == nullptr);
    REQUIRE(dynamicSlpAllocations.empty());

    std::cout << "PASS: PC render-data loader 0x00418F30\n";
    return 0;
}
