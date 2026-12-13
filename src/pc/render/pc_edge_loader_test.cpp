// Behavior and optional retail-data test for the PC-native edge loader at
// 0x00418BD0. Without arguments this executable runs a synthetic CTest. With
// one argument it changes to that Age of Empires II install directory and
// validates the real retail edge files.

#include "binary_file_reader.h"
#include "render.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <windows.h>

namespace {

constexpr int kMismatch = 2;
constexpr int kUsage = 3;
constexpr std::uint32_t kEdgeGroupCount = 17;
constexpr std::uint32_t kTilePairCount = 47;
constexpr std::uint32_t kBlockEntryCount = 47;
constexpr std::uint8_t kUnsupportedEdge = 0xFF;

struct Allocation {
    void *pointer;
    std::uint32_t size;
};

std::vector<Allocation> allocations;
std::vector<std::uint32_t> allocationSizes;
std::vector<void *> freedPointers;
int failures = 0;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        ++failures;
    }
}

void VerifyLayoutContracts() {
    static_assert(offsetof(aoe2::pc::RenderManager, tileEdgeData) == 0x198);
    static_assert(offsetof(aoe2::pc::RenderManager, blockEdgeData) == 0x19C);
    static_assert(offsetof(aoe2::pc::RenderManager, edgeTransitionTable) == 0x1B4);
    static_assert(sizeof(aoe2::pc::RenderManager) >= 0x2B4);
}

void AppendUInt32(std::vector<std::uint8_t> &data, std::uint32_t value) {
    data.push_back(static_cast<std::uint8_t>(value));
    data.push_back(static_cast<std::uint8_t>(value >> 8));
    data.push_back(static_cast<std::uint8_t>(value >> 16));
    data.push_back(static_cast<std::uint8_t>(value >> 24));
}

std::uint32_t ReadUInt32(const std::uint8_t *data) {
    std::uint32_t value = 0;
    std::memcpy(&value, data, sizeof(value));
    return value;
}

void StoreUInt32(std::uint8_t *data, std::uint32_t value) {
    std::memcpy(data, &value, sizeof(value));
}

std::vector<std::uint8_t> MakeTileEdgeData() {
    constexpr std::uint32_t groupSize = kTilePairCount * 8;
    std::vector<std::uint8_t> data;
    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        AppendUInt32(data, 0x44 + group * groupSize);
    }

    std::uint32_t rawValue = 0x1000;
    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        for (std::uint32_t pair = 0; pair < kTilePairCount; ++pair) {
            const std::uint32_t left = group == 0 && pair == 0 ? 0 : rawValue++;
            const std::uint32_t right = group == 0 && pair == 1 ? 0 : rawValue++;
            AppendUInt32(data, left);
            AppendUInt32(data, right);
        }
    }
    return data;
}

std::vector<std::uint8_t> MakeBlockEdgeData() {
    constexpr std::uint32_t groupSize = kBlockEntryCount * 4;
    std::vector<std::uint8_t> data;
    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        AppendUInt32(data, 0x44 + group * groupSize);
    }

    std::uint32_t rawValue = 0x2000;
    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        for (std::uint32_t entry = 0; entry < kBlockEntryCount; ++entry) {
            const std::uint32_t value = group == 0 && entry == 1 ? 0 : rawValue++;
            AppendUInt32(data, value);
        }
    }
    return data;
}

std::vector<std::uint8_t> ReadAll(const char *path) {
    std::ifstream file(path, std::ios::binary);
    Check(static_cast<bool>(file), path);
    if (!file) {
        return {};
    }
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

std::vector<std::uint8_t> RelocatedTileData(const std::vector<std::uint8_t> &raw, void *storage) {
    std::vector<std::uint8_t> result = raw;
    auto *bytes = result.data();
    const auto base = reinterpret_cast<std::uintptr_t>(storage);

    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        const std::uintptr_t relative = ReadUInt32(bytes + group * 4);
        StoreUInt32(bytes + group * 4, static_cast<std::uint32_t>(relative + base));
        auto *pairs = bytes + relative;
        for (std::uint32_t pair = 0; pair < kTilePairCount; ++pair) {
            std::uint32_t left = ReadUInt32(pairs + pair * 8);
            if (left != 0) {
                left = static_cast<std::uint32_t>(left + base);
                StoreUInt32(pairs + pair * 8, left);
            }
            std::uint32_t right = ReadUInt32(pairs + pair * 8 + 4);
            if (right != 0) {
                right = static_cast<std::uint32_t>(right + base);
                StoreUInt32(pairs + pair * 8 + 4, right);
            }
        }
    }
    return result;
}

std::vector<std::uint8_t> RelocatedBlockData(const std::vector<std::uint8_t> &raw, void *storage) {
    std::vector<std::uint8_t> result = raw;
    auto *bytes = result.data();
    const auto base = reinterpret_cast<std::uintptr_t>(storage);

    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        const std::uintptr_t relative = ReadUInt32(bytes + group * 4);
        StoreUInt32(bytes + group * 4, static_cast<std::uint32_t>(relative + base));
        auto *entries = bytes + relative;
        for (std::uint32_t entry = 0; entry < kBlockEntryCount; ++entry) {
            std::uint32_t value = ReadUInt32(entries + entry * 4);
            if (value != 0) {
                value = static_cast<std::uint32_t>(value + base);
                StoreUInt32(entries + entry * 4, value);
            }
        }
    }
    return result;
}

std::vector<std::uint8_t> ExpectedEdgeTransitions() {
    std::vector<std::uint8_t> transitions(0x100, kUnsupportedEdge);
    std::uint8_t nextValue = 0;

    for (std::uint32_t index = 0; index < 0x100; ++index) {
        const bool bit0 = (index & 0x01) != 0;
        const bool bit1 = (index & 0x02) != 0;
        const bool bit2 = (index & 0x04) != 0;
        bool bit3 = (index & 0x08) != 0;
        const bool bit4 = (index & 0x10) != 0;
        const bool bit5 = (index & 0x20) != 0;
        const bool bit6 = (index & 0x40) != 0;
        const bool bit7 = (index & 0x80) != 0;

        bool usable = true;
        if (bit7 && (bit0 || bit3)) {
            usable = false;
        }
        if (bit6 && (bit2 || bit3)) {
            usable = false;
        }
        if (bit5 && (bit1 || bit2)) {
            usable = false;
        }
        if (bit4 && (bit0 || bit1)) {
            usable = false;
        }

        if (bit4 && !bit0 && !bit1 && usable) {
            transitions[index] = nextValue++;
        }
    }

    for (std::uint32_t index = 0; index < 0x100; ++index) {
        if (transitions[index] != kUnsupportedEdge) {
            continue;
        }

        bool bit0 = (index & 0x01) != 0;
        bool bit1 = (index & 0x02) != 0;
        bool bit2 = (index & 0x04) != 0;
        bool bit3 = (index & 0x08) != 0;
        const bool bit4 = (index & 0x10) != 0;
        const bool bit5 = (index & 0x20) != 0;
        const bool bit6 = (index & 0x40) != 0;
        const bool bit7 = (index & 0x80) != 0;

        if (bit7) {
            bit3 = false;
            bit0 = false;
        }
        if (bit6) {
            bit3 = false;
            bit2 = false;
        }
        if (bit5) {
            bit2 = false;
            bit1 = false;
        }
        if (bit4) {
            bit1 = false;
            bit0 = false;
        }

        const std::uint32_t packed = (bit7 ? 0x80u : 0u) | (bit6 ? 0x40u : 0u) | (bit5 ? 0x20u : 0u) | (bit4 ? 0x10u : 0u) | (bit3 ? 0x08u : 0u) |
                                     (bit2 ? 0x04u : 0u) | (bit1 ? 0x02u : 0u) | (bit0 ? 0x01u : 0u);
        transitions[index] = transitions[packed];
    }

    return transitions;
}

class TemporaryDataDirectory {
  public:
    ~TemporaryDataDirectory() {
        Remove();
    }

    void Write(const char *fileName, const std::vector<std::uint8_t> &contents) {
        fileNames_.push_back(fileName);
        const HANDLE file = CreateFileA(fileName, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) {
            std::cerr << "CreateFileA failed for " << fileName << ": " << GetLastError() << '\n';
            ++failures;
            return;
        }

        std::uint32_t offset = 0;
        while (offset < contents.size()) {
            const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(0x10000, contents.size() - offset));
            DWORD written = 0;
            if (!WriteFile(file, contents.data() + offset, chunk, &written, nullptr) || written != chunk) {
                std::cerr << "WriteFile failed for " << fileName << '\n';
                ++failures;
                break;
            }
            offset += chunk;
        }
        if (!CloseHandle(file)) {
            ++failures;
        }
    }

    void Remove() {
        if (removed_) {
            return;
        }

        for (auto iterator = fileNames_.rbegin(); iterator != fileNames_.rend(); ++iterator) {
            if (!DeleteFileA(iterator->c_str())) {
                std::cerr << "DeleteFileA failed for " << *iterator << ": " << GetLastError() << '\n';
                ++failures;
            }
        }
        fileNames_.clear();
        removed_ = true;

        static_cast<void>(RemoveDirectoryA("DATA"));
    }

  private:
    std::vector<std::string> fileNames_;
    bool removed_ = false;
};

void VerifySuccess(const std::vector<std::uint8_t> &tileData, const std::vector<std::uint8_t> &blockData, aoe2::pc::RenderManager &manager) {
    Check(allocationSizes.size() == 3, "edge allocation count");
    Check(allocationSizes.size() > 2, "edge allocation vector has payloads");
    if (allocationSizes.size() >= 3) {
        Check(allocationSizes[0] == 0x110, "edge reader allocation size");
        Check(allocationSizes[1] == static_cast<std::uint32_t>(tileData.size()), "tile edge allocation size");
        Check(allocationSizes[2] == static_cast<std::uint32_t>(blockData.size()), "block edge allocation size");
        Check(manager.tileEdgeData == allocations[1].pointer, "tile edge allocation association");
        Check(manager.blockEdgeData == allocations[2].pointer, "block edge allocation association");
    }

    Check(manager.tileEdgeData != nullptr, "tile edge data is present");
    Check(manager.blockEdgeData != nullptr, "block edge data is present");

    if (manager.tileEdgeData != nullptr) {
        const std::vector<std::uint8_t> expectedTile = RelocatedTileData(tileData, manager.tileEdgeData);
        const auto *actualTile = static_cast<const std::uint8_t *>(manager.tileEdgeData);
        std::size_t tileDifference = expectedTile.size();
        for (std::size_t index = 0; index < expectedTile.size(); ++index) {
            if (actualTile[index] != expectedTile[index]) {
                tileDifference = index;
                break;
            }
        }
        if (tileDifference != expectedTile.size()) {
            std::cerr << "tile difference at 0x" << std::hex << tileDifference << ": actual 0x" << static_cast<unsigned>(actualTile[tileDifference])
                      << ", expected 0x" << static_cast<unsigned>(expectedTile[tileDifference]) << std::dec << '\n';
        }
        Check(std::memcmp(manager.tileEdgeData, expectedTile.data(), expectedTile.size()) == 0, "relocated tile edge bytes");
    }
    if (manager.blockEdgeData != nullptr) {
        const std::vector<std::uint8_t> expectedBlock = RelocatedBlockData(blockData, manager.blockEdgeData);
        Check(std::memcmp(manager.blockEdgeData, expectedBlock.data(), expectedBlock.size()) == 0, "relocated block edge bytes");
    }

    const std::vector<std::uint8_t> expected = ExpectedEdgeTransitions();
    Check(std::equal(expected.begin(), expected.end(), manager.edgeTransitionTable), "edge transition table");
    Check(std::count(std::begin(manager.edgeTransitionTable), std::end(manager.edgeTransitionTable), kUnsupportedEdge) == 128,
          "unsupported edge transition count");
    Check(freedPointers.size() == 1, "only the edge reader is freed on success");
}

int RunSyntheticTest() {
    if (!CreateDirectoryA("DATA", nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
        std::cerr << "failed to create synthetic DATA directory\n";
        return kMismatch;
    }

    TemporaryDataDirectory dataDirectory;
    const std::vector<std::uint8_t> tileData = MakeTileEdgeData();
    const std::vector<std::uint8_t> blockData = MakeBlockEdgeData();
    dataDirectory.Write("DATA\\TILEEDGE.DAT", tileData);
    dataDirectory.Write("DATA\\BLKEDGE.DAT", blockData);

    aoe2::pc::RenderManager manager{};
    manager.LoadEdgeData();
    VerifySuccess(tileData, blockData, manager);
    std::free(manager.tileEdgeData);
    std::free(manager.blockEdgeData);

    dataDirectory.Remove();
    allocations.clear();
    allocationSizes.clear();
    freedPointers.clear();

    aoe2::pc::RenderManager failureManager{};
    failureManager.LoadEdgeData();
    Check(allocationSizes.size() == 1, "failure allocation count");
    Check(allocationSizes.size() == 1 && allocationSizes[0] == 0x110, "failure reader allocation size");
    Check(freedPointers.size() == 1, "failure reader cleanup");

    if (failures != 0) {
        std::cerr << failures << " synthetic edge loader checks failed\n";
        return kMismatch;
    }
    std::cout << "PASS: synthetic PC edge loader 0x00418BD0\n";
    return 0;
}

int RunRetailTest(const char *installRoot) {
    if (!SetCurrentDirectoryA(installRoot)) {
        std::cerr << "failed to enter retail install directory: " << installRoot << '\n';
        return kUsage;
    }

    const std::vector<std::uint8_t> tileData = ReadAll("DATA\\TILEEDGE.DAT");
    const std::vector<std::uint8_t> blockData = ReadAll("DATA\\BLKEDGE.DAT");
    aoe2::pc::RenderManager manager{};
    manager.LoadEdgeData();
    VerifySuccess(tileData, blockData, manager);
    std::free(manager.tileEdgeData);
    std::free(manager.blockEdgeData);

    if (failures != 0) {
        std::cerr << failures << " retail edge loader checks failed\n";
        return kMismatch;
    }
    std::cout << "PASS: retail PC edge loader 0x00418BD0\n";
    return 0;
}

} // namespace

extern "C" void *AllocateMemory_006137B0(std::uint32_t size) {
    void *pointer = std::malloc(size == 0 ? 1 : size);
    if (pointer == nullptr) {
        std::abort();
    }
    allocations.push_back({pointer, size});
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

int main(int argc, char **argv) {
    VerifyLayoutContracts();

    if (argc == 1) {
        return RunSyntheticTest();
    }
    if (argc == 2 && argv[1] != nullptr) {
        return RunRetailTest(argv[1]);
    }

    std::cerr << "usage: aoe2_pc_edge_loader_test [install-root]\n";
    return kUsage;
}
