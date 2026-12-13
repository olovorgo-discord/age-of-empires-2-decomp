// Readable 1.0c image target range 0x00418BD0 through 0x00418F26.
// The inventory symbol slot for this routine ends at 0x00418F30.
//
// This 32-bit thiscall method loads the terrain edge databases. It allocates
// one 0x110-byte reader through 0x006137B0, constructs it from
// "DATA\\TILEEDGE.DAT" through 0x00542B70, and opens it through 0x00542D10.
// The whole file is allocated and read into RenderManager +0x198. The reader is
// closed through 0x00542DD0, exact reads use 0x00542EA0, and reopening uses
// 0x00542CE0 with
// "DATA\\BLKEDGE.DAT", and the second whole file is allocated at +0x19C.
//
// Each file starts with seventeen little-endian relative offsets. All
// seventeen words receive the allocated base address. TILEEDGE groups contain
// forty-seven eight-byte pairs. BLKEDGE groups contain forty-seven four-byte
// entries. A zero word or pair field is preserved. Every non-zero field
// receives
// the allocated base address.
//
// The routine then builds the 256-byte edge transition table at +0x1B4. The
// first pass reserves sequential values for arrangements where bit four is
// set, bits zero and one are clear, and no higher edge invalidates a lower
// opposing edge. Invalid or unsupported arrangements keep 0xFF. The second
// pass folds unsupported-but-valid arrangements by clearing lower bits that a
// higher opposing edge supersedes and copies the transition for that reduced
// arrangement.
//
// Following a non-null reader allocation, any input, payload-allocation,
// read, or close failure jumps to the shared cleanup path. Only the reader is
// destroyed and freed there through 0x006137BE. The two allocated database
// buffers remain owned by RenderManager.
//
// Byte-equivalence verification is still pending.

#include "binary_file_reader.h"
#include "render.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

namespace aoe2::pc {

static_assert(sizeof(std::uintptr_t) == 4, "edge offsets are reconstructed as 32-bit words");

extern "C" void *AllocateMemory_006137B0(std::uint32_t size);
extern "C" void FreeMemory_006137BE(void *pointer);

namespace {

constexpr std::uint32_t kEdgeGroupCount = 17;
constexpr std::uint32_t kTilePairCount = 47;
constexpr std::uint32_t kBlockEntryCount = 47;
constexpr std::uint8_t kUnsupportedTransition = 0xff;

std::uintptr_t ReadAddress(std::uint8_t *bytes) {
    std::uintptr_t value = 0;
    std::memcpy(&value, bytes, sizeof(value));
    return value;
}

void StoreAddress(std::uint8_t *bytes, std::uintptr_t value) {
    std::memcpy(bytes, &value, sizeof(value));
}

void RelocateEdgeGroupOffsets(std::uint8_t *data) {
    const auto base = reinterpret_cast<std::uintptr_t>(data);
    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        const std::uintptr_t relative = ReadAddress(data + group * 4);
        StoreAddress(data + group * 4, relative + base);
    }
}

void RelocateTileEdgeData(void *storage) {
    auto *data = static_cast<std::uint8_t *>(storage);
    RelocateEdgeGroupOffsets(data);

    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        std::uint8_t *pairs = reinterpret_cast<std::uint8_t *>(ReadAddress(data + group * 4));
        for (std::uint32_t pair = 0; pair < kTilePairCount; ++pair) {
            std::uintptr_t left = ReadAddress(pairs + pair * 8);
            if (left != 0) {
                left += reinterpret_cast<std::uintptr_t>(data);
                StoreAddress(pairs + pair * 8, left);
            }
            std::uintptr_t right = ReadAddress(pairs + pair * 8 + 4);
            if (right != 0) {
                right += reinterpret_cast<std::uintptr_t>(data);
                StoreAddress(pairs + pair * 8 + 4, right);
            }
        }
    }
}

void RelocateBlockEdgeData(void *storage) {
    auto *data = static_cast<std::uint8_t *>(storage);
    RelocateEdgeGroupOffsets(data);

    for (std::uint32_t group = 0; group < kEdgeGroupCount; ++group) {
        std::uint8_t *entries = reinterpret_cast<std::uint8_t *>(ReadAddress(data + group * 4));
        for (std::uint32_t entry = 0; entry < kBlockEntryCount; ++entry) {
            std::uintptr_t value = ReadAddress(entries + entry * 4);
            if (value != 0) {
                value += reinterpret_cast<std::uintptr_t>(data);
                StoreAddress(entries + entry * 4, value);
            }
        }
    }
}

void BuildEdgeTransitionTable(std::uint8_t (&transitions)[0x100]) {
    for (std::uint8_t &transition : transitions) {
        transition = kUnsupportedTransition;
    }

    std::uint8_t nextTransition = 0;
    for (std::uint32_t arrangement = 0; arrangement < 0x100; ++arrangement) {
        const bool bit0 = (arrangement & 0x01) != 0;
        const bool bit1 = (arrangement & 0x02) != 0;
        const bool bit2 = (arrangement & 0x04) != 0;
        const bool bit3 = (arrangement & 0x08) != 0;
        const bool bit4 = (arrangement & 0x10) != 0;
        const bool bit5 = (arrangement & 0x20) != 0;
        const bool bit6 = (arrangement & 0x40) != 0;
        const bool bit7 = (arrangement & 0x80) != 0;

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

        if (bit4 && !bit0 && !bit1 && usable) {
            transitions[arrangement] = nextTransition++;
        }
    }

    for (std::uint32_t arrangement = 0; arrangement < 0x100; ++arrangement) {
        if (transitions[arrangement] != kUnsupportedTransition) {
            continue;
        }

        bool bit0 = (arrangement & 0x01) != 0;
        bool bit1 = (arrangement & 0x02) != 0;
        bool bit2 = (arrangement & 0x04) != 0;
        bool bit3 = (arrangement & 0x08) != 0;
        const bool bit4 = (arrangement & 0x10) != 0;
        const bool bit5 = (arrangement & 0x20) != 0;
        const bool bit6 = (arrangement & 0x40) != 0;
        const bool bit7 = (arrangement & 0x80) != 0;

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

        const std::uint32_t reduced = (bit7 ? 0x80u : 0u) | (bit6 ? 0x40u : 0u) | (bit5 ? 0x20u : 0u) | (bit4 ? 0x10u : 0u) | (bit3 ? 0x08u : 0u) |
                                      (bit2 ? 0x04u : 0u) | (bit1 ? 0x02u : 0u) | (bit0 ? 0x01u : 0u);
        transitions[arrangement] = transitions[reduced];
    }
}

} // namespace

void RenderManager::LoadEdgeData() {
    void *readerStorage = AllocateMemory_006137B0(0x110);
    auto *reader = static_cast<BinaryFileReader *>(readerStorage);
    if (readerStorage == nullptr) {
        return;
    }
    reader = new (readerStorage) BinaryFileReader("DATA\\TILEEDGE.DAT");

    const bool loaded = reader->Open() && [this, reader]() {
        tileEdgeData = AllocateMemory_006137B0(reader->fileSize());
        if (!reader->Read(tileEdgeData, reader->fileSize())) {
            return false;
        }
        if (!reader->Close()) {
            return false;
        }
        RelocateTileEdgeData(tileEdgeData);
        return reader->OpenPath("DATA\\BLKEDGE.DAT");
    }() && [this, reader]() {
        blockEdgeData = AllocateMemory_006137B0(reader->fileSize());
        if (!reader->Read(blockEdgeData, reader->fileSize())) {
            return false;
        }
        if (!reader->Close()) {
            return false;
        }
        RelocateBlockEdgeData(blockEdgeData);
        BuildEdgeTransitionTable(edgeTransitionTable);
        return true;
    }();

    if (!loaded) {
        static_cast<void>(reader->Close());
    }
    FreeMemory_006137BE(reader);
}

} // namespace aoe2::pc
