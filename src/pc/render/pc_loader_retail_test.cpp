// Optional retail-data regression test. Supply the local Age of Empires II
// install directory as argv[1]. The executable changes to that directory and
// exercises the promoted 0x00418F30 loader against real DATA assets.

#include "binary_file_reader.h"
#include "render.h"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <algorithm>
#include <iostream>
#include <vector>

namespace {
struct Allocation {
    void *pointer;
    std::uint32_t size;
};
std::vector<Allocation> allocations;
std::vector<std::uint32_t> allocationSizes;
std::vector<void *> freedPointers;
std::vector<Allocation> dynamicSlpAllocations;
void *cleanupSupportSelf = nullptr;
void *dynamicSlpDestructorSelf = nullptr;
int cleanupSupportCalls = 0;
int dynamicSlpDestructorCalls = 0;
int failures = 0;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        ++failures;
    }
}

std::vector<std::uint8_t> ReadAll(const char *path) {
    std::ifstream file(path, std::ios::binary);
    Check(static_cast<bool>(file), path);
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

std::uint32_t TakeSize(std::vector<std::uint8_t>::const_iterator &position) {
    std::uint32_t value = 0;
    std::memcpy(&value, &*position, sizeof(value));
    position += sizeof(value);
    return value;
}

struct SizedFile {
    std::vector<std::vector<std::uint8_t> > blocks;
    std::uint32_t ConsumeSize(std::size_t index) {
        return static_cast<std::uint32_t>(blocks[index].size());
    }
};

SizedFile ReadSizedFile(const char *path, std::uint32_t blockCount) {
    SizedFile result;
    const std::vector<std::uint8_t> data = ReadAll(path);
    auto position = data.begin();
    for (std::uint32_t index = 0; index < blockCount; ++index) {
        const std::uint32_t size = TakeSize(position);
        result.blocks.emplace_back(position, position + size);
        position += size;
    }
    Check(position == data.end(), "size-prefixed input consumed exactly");
    return result;
}
} // namespace

extern "C" std::uint32_t RenderDataLoadedFlag_00683CC0 = 0;
extern "C" void *RenderDataTablePointer_00683C80 = nullptr;

extern "C" void *AllocateMemory_006137B0(std::uint32_t size) {
    void *pointer = std::malloc(size == 0 ? 1 : size);
    Check(pointer != nullptr, "allocation succeeded");
    allocations.push_back({pointer, size});
    allocationSizes.push_back(size);
    return pointer;
}

extern "C" void *AllocateMemory_006146C3(std::uint32_t size) {
    void *pointer = std::malloc(size == 0 ? 1 : size);
    Check(pointer != nullptr, "dynamic SLP allocation succeeded");
    dynamicSlpAllocations.push_back({pointer, size});
    return pointer;
}

extern "C" void FreeMemory_006137BE(void *pointer) {
    if (pointer == nullptr)
        return;
    freedPointers.push_back(pointer);
    std::free(pointer);
}

extern "C" void CleanupRenderSupport_00586640(aoe2::pc::RenderSupportObject *self) {
    ++cleanupSupportCalls;
    cleanupSupportSelf = self;
}

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    if (pointer == nullptr)
        return;
    ++dynamicSlpDestructorCalls;
    dynamicSlpDestructorSelf = pointer;
    std::free(pointer);
}

extern "C" std::int32_t DecommitVirtualMemory_00543950(
    void *address, std::uint32_t size) {
    static_cast<void>(address);
    static_cast<void>(size);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2 || argv[1] == nullptr) {
        std::cerr << "usage: aoe2_pc_loader_retail_test "
                  << "\"C:\\path\\to\\Age of Empires II\"\n";
        return 3;
    }
    if (!SetCurrentDirectoryA(argv[1])) {
        std::cerr << "failed to enter retail install directory: " << argv[1] << "\n";
        return 3;
    }

    aoe2::pc::RenderManager manager{};
    manager.LoadRenderData();

    std::vector<std::uint32_t> expectedSizes{0x110};
    expectedSizes.insert(expectedSizes.end(), 10, 0x8000);
    const std::vector<std::uint8_t> expectedViewData = ReadAll("DATA\\VIEW_ICM.DAT");

    SizedFile stemplets = ReadSizedFile("DATA\\STEMPLET.DAT", 17);
    for (const auto &block : stemplets.blocks)
        expectedSizes.push_back(static_cast<std::uint32_t>(block.size()));

    SizedFile filters = ReadSizedFile("DATA\\FilterMaps.dat", 17);
    for (const auto &block : filters.blocks)
        expectedSizes.push_back(static_cast<std::uint32_t>(block.size()));

    SizedFile lights = ReadSizedFile("DATA\\LightMaps.dat", 18);
    for (const auto &block : lights.blocks)
        expectedSizes.push_back(static_cast<std::uint32_t>(block.size()));

    SizedFile patterns = ReadSizedFile("DATA\\PatternMasks.dat", 40);
    for (const auto &block : patterns.blocks)
        expectedSizes.push_back(static_cast<std::uint32_t>(block.size()));

    const std::vector<std::uint8_t> blend = ReadAll("DATA\\blendomatic.dat");
    auto blendPosition = blend.begin();
    const std::uint32_t groupCount = TakeSize(blendPosition);
    const std::uint32_t layerCountHeader = TakeSize(blendPosition);
    Check(groupCount == 9, "blend group header count");
    Check(layerCountHeader == 31, "blend layer header count");

    std::vector<SizedFile> blendRows(9);
    std::vector<std::vector<std::uint32_t> > blendModes(9);
    for (std::uint32_t group = 0; group < groupCount; ++group) {
        const std::uint32_t rowCount = TakeSize(blendPosition);
        Check(rowCount > 0, "blend row count is positive");
        std::vector<std::uint8_t> active(31);
        for (std::uint8_t &flag : active)
            flag = *blendPosition++;

        std::vector<std::uint8_t> modeBytes(rowCount * 4);
        std::copy_n(blendPosition, modeBytes.size(), modeBytes.begin());
        blendPosition += modeBytes.size();
        blendModes[group].resize(rowCount);
        std::memcpy(blendModes[group].data(), modeBytes.data(), modeBytes.size());
        expectedSizes.push_back(rowCount * 4);

        for (std::uint32_t row = 0; row < 31; ++row) {
            if (active[row] == 0)
                continue;
            blendRows[group].blocks.emplace_back(blendPosition, blendPosition + rowCount);
            blendPosition += rowCount;
            expectedSizes.push_back(rowCount);
        }
    }
    Check(blendPosition == blend.end(), "blendomatic consumed exactly");

    SizedFile loqs = ReadSizedFile("DATA\\LoqMaps.dat", 17);
    for (const auto &block : loqs.blocks)
        expectedSizes.push_back(static_cast<std::uint32_t>(block.size()));
    expectedSizes.push_back(0x400);
    expectedSizes.push_back(0x400);
    expectedSizes.push_back(0x1c);

    Check(allocations.size() == 411, "retail allocation count");
    Check(allocationSizes == expectedSizes, "retail allocation-size sequence");
    if (allocationSizes != expectedSizes)
        std::cerr << "actual " << allocationSizes.size() << " allocations, expected " << expectedSizes.size() << '\n';

    std::size_t allocationIndex = 1;
    for (std::uint32_t block = 0; block < 10; ++block) {
        Check(manager.viewIcmMaps[block] == allocations[allocationIndex].pointer, "view ICM allocation association");
        const auto *bytes = static_cast<const std::uint8_t *>(manager.viewIcmMaps[block]);
        const std::size_t expectedOffset = static_cast<std::size_t>(block) * 0x8000;
        Check(std::memcmp(bytes, expectedViewData.data() + expectedOffset, 0x8000) == 0, "retail view ICM payload");
        ++allocationIndex;
    }

    for (std::uint32_t index = 0; index < 17; ++index) {
        Check(manager.terrainTemplates[index] == allocations[allocationIndex].pointer, "terrain-template allocation association");
        auto *actual = static_cast<std::uint8_t *>(manager.terrainTemplates[index]);
        std::vector<std::uint8_t> expected = stemplets.blocks[index];
        std::uintptr_t offset14 = 0;
        std::uintptr_t offset18 = 0;
        std::memcpy(&offset14, expected.data() + 0x14, sizeof(offset14));
        std::memcpy(&offset18, expected.data() + 0x18, sizeof(offset18));
        offset14 += reinterpret_cast<std::uintptr_t>(actual);
        offset18 += reinterpret_cast<std::uintptr_t>(actual);
        std::memcpy(expected.data() + 0x14, &offset14, sizeof(offset14));
        std::memcpy(expected.data() + 0x18, &offset18, sizeof(offset18));
        Check(std::memcmp(actual, expected.data(), expected.size()) == 0, "terrain-template payload and relocation");
        ++allocationIndex;
    }

    auto checkPlainBlocks = [&](void **actual, SizedFile &expected, const char *name) {
        for (std::uint32_t index = 0; index < expected.blocks.size(); ++index) {
            Check(actual[index] == allocations[allocationIndex].pointer, "plain-block allocation association");
            Check(std::memcmp(actual[index], expected.blocks[index].data(), expected.blocks[index].size()) == 0, name);
            ++allocationIndex;
        }
    };
    checkPlainBlocks(manager.filterMapBlocks, filters, "filter map payload");
    checkPlainBlocks(manager.lightMapBlocks, lights, "light map payload");
    checkPlainBlocks(manager.patternMaskBlocks, patterns, "pattern payload");

    for (std::uint32_t group = 0; group < 9; ++group) {
        aoe2::pc::BlendGroup &actual = manager.blendGroups[group];
        Check(actual.layerCount == blendModes[group].size(), "blend row count");
        Check(actual.layerTable == allocations[allocationIndex].pointer, "blend mode allocation association");
        Check(std::memcmp(actual.layerTable, blendModes[group].data(), blendModes[group].size() * sizeof(std::uint32_t)) == 0,
              "blend mode table payload");
        ++allocationIndex;

        std::size_t expectedRowIndex = 0;
        for (std::uint32_t row = 0; row < 31; ++row) {
            if (expectedRowIndex < blendRows[group].blocks.size() && blendRows[group].blocks[expectedRowIndex].size() == actual.layerCount) {
                Check(actual.activeLayers[row] == 1, "active blend row");
                Check(actual.layerRows[row] == allocations[allocationIndex].pointer, "active blend row allocation association");
                Check(std::memcmp(actual.layerRows[row], blendRows[group].blocks[expectedRowIndex].data(), actual.layerCount) == 0,
                      "blend row payload");
                ++allocationIndex;
                ++expectedRowIndex;
            } else {
                Check(actual.activeLayers[row] == 0, "inactive blend row");
                Check(actual.layerRows[row] == nullptr, "inactive blend row remains null");
            }
        }
        Check(expectedRowIndex == blendRows[group].blocks.size(), "all active blend rows consumed");
    }

    checkPlainBlocks(manager.loqMapBlocks, loqs, "LOQ map payload");

    for (std::uint32_t index = 0; index < 25; ++index) {
        const std::uint32_t value = 1 + index * 4;
        Check(manager.blendCoordinates[index] == value, "forward blend-coordinate span");
        Check(manager.blendCoordinates[48 - index] == value, "reverse blend-coordinate span");
    }
    Check(manager.blendMaskTable == allocations[allocationIndex++].pointer, "blend-mask allocation");
    Check(manager.blendCombinationTable == allocations[allocationIndex++].pointer, "blend-combination allocation");
    Check(manager.renderAssetObject == allocations[allocationIndex++].pointer, "render asset object");
    Check(dynamicSlpAllocations.size() == 1, "one dynamic SLP allocation");
    Check(dynamicSlpAllocations[0].size == 3380, "retail dynamic SLP allocation size");

    auto *renderAsset = static_cast<aoe2::pc::DynamicSlp *>(manager.renderAssetObject);
    Check(renderAsset->format == 1, "retail dynamic SLP format");
    Check(renderAsset->allocationSize == 3380, "retail dynamic SLP allocation size");
    Check(renderAsset->frameArray == nullptr, "retail dynamic SLP field +0x08");
    Check(renderAsset->allocation == dynamicSlpAllocations[0].pointer, "retail dynamic SLP allocation");
    Check(renderAsset->frameTable == reinterpret_cast<std::uint32_t *>(static_cast<std::uint8_t *>(dynamicSlpAllocations[0].pointer) + 0x20),
          "retail dynamic SLP frame table");
    Check(renderAsset->isValid, "retail dynamic SLP is valid");
    Check(renderAsset->frameCount == 1, "retail dynamic SLP frame count");

    const auto *dynamicSlpHeader = reinterpret_cast<const std::uint32_t *>(renderAsset->allocation);
    Check(dynamicSlpHeader[0] == 0x322e304eu, "retail dynamic SLP signature");
    Check(dynamicSlpHeader[1] == 1, "retail dynamic SLP version");
    Check(std::memcmp(static_cast<std::uint8_t *>(renderAsset->allocation) + 8, "Dynamically GeneratedSLP", 24) == 0,
          "retail dynamic SLP header name");
    Check(renderAsset->frameTable[0] == 0x40 + 49 * 4, "retail dynamic SLP second-table offset");
    Check(renderAsset->frameTable[1] == 0x40, "retail dynamic SLP first-table offset");
    Check(renderAsset->frameTable[4] == 97, "retail dynamic SLP width");
    Check(renderAsset->frameTable[5] == 49, "retail dynamic SLP height");
    Check(renderAsset->frameTable[6] == 0, "retail dynamic SLP origin X");
    Check(renderAsset->frameTable[7] == 0, "retail dynamic SLP origin Y");

    const auto *firstTable = reinterpret_cast<const std::uint32_t *>(static_cast<std::uint8_t *>(renderAsset->allocation) + 0x40);
    const auto *secondTable = reinterpret_cast<const std::uint32_t *>(static_cast<std::uint8_t *>(renderAsset->allocation) + 0x40 + 49 * 4);
    Check(firstTable[0] == 0x00300030, "retail dynamic SLP first-table first value");
    Check(secondTable[0] == 456, "retail dynamic SLP second-table first value");
    Check(firstTable[48] == 0x00300030, "retail dynamic SLP first-table last value");
    Check(secondTable[48] == 2921, "retail dynamic SLP second-table last value");
    Check(RenderDataLoadedFlag_00683CC0 == 1, "success global flag");
    Check(RenderDataTablePointer_00683C80 == manager.viewIcmMaps, "success global table pointer");
    Check(allocationIndex == allocations.size(), "all allocations inspected");

    int renderSupportStorage = 0;
    manager.renderSupportObject = reinterpret_cast<aoe2::pc::RenderSupportObject *>(&renderSupportStorage);
    void *expectedDynamicSlpAllocation = renderAsset->allocation;
    manager.ReleaseRenderData();

    Check(cleanupSupportCalls == 1, "render-support cleanup ran once");
    Check(cleanupSupportSelf == manager.renderSupportObject, "render-support cleanup received the owner");
    Check(dynamicSlpDestructorCalls == 1, "dynamically generated SLP internal allocation was released once");
    Check(dynamicSlpDestructorSelf == expectedDynamicSlpAllocation, "dynamically generated SLP internal allocation was released");
    Check(freedPointers.size() == allocations.size(), "render-data cleanup freed every allocation");

    std::vector<void *> actualFreed;
    actualFreed.reserve(freedPointers.size());
    for (const Allocation &allocation : allocations) {
        actualFreed.push_back(allocation.pointer);
    }
    std::sort(actualFreed.begin(), actualFreed.end());
    std::sort(freedPointers.begin(), freedPointers.end());
    Check(freedPointers == actualFreed, "render-data cleanup freed each allocation once");

    Check(manager.blendMaskTable == nullptr, "cleanup cleared blend masks");
    Check(manager.blendCombinationTable == nullptr, "cleanup cleared blend combinations");
    Check(manager.renderAssetObject == nullptr, "cleanup cleared render asset object");
    Check(manager.renderSupportObject == reinterpret_cast<aoe2::pc::RenderSupportObject *>(&renderSupportStorage),
          "cleanup retained render-support owner");
    for (aoe2::pc::BlendGroup &group : manager.blendGroups) {
        Check(group.layerTable == nullptr, "cleanup cleared blend mode table");
        for (void *row : group.layerRows) {
            Check(row == nullptr, "cleanup cleared blend row");
        }
        for (std::uint8_t active : group.activeLayers) {
            Check(active == 0, "cleanup cleared active blend flag");
        }
    }

    if (failures != 0) {
        std::cerr << failures << " retail loader checks failed\n";
        return 2;
    }
    std::cout << "PASS: retail render-data loader, " << allocations.size() << " allocations and one dynamic SLP verified\n";
    return 0;
}
