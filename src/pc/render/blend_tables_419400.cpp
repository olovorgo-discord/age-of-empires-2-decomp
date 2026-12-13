// Readable 1.0c image target: 0x00419400 through 0x004195CD, inclusive.
//
// The original routine is a 32-bit thiscall method with no stack arguments.
// It allocates two 0x400-byte tables through 0x006137B0 and stores them at
// RenderManager +0xBE8 and +0xBEC. It then iterates all 0x100 terrain
// blending combination indices.
//
// Bits 0 through 3 initially select blend codes 0x13, 0x12, 0x10, and 0x11.
// Bits 4 through 7 disable pairs of earlier selections. Bit 4 clears codes
// 0x13 and 0x12; bit 5 clears 0x12 and 0x10; bit 6 clears 0x10 and 0x11; and
// bit 7 clears 0x11 and 0x13. The upper nibble appends one additional code
// according to the observed jump table at 0x004195D0.
//
// For each index the mask table receives the bitwise union of 1 shifted by
// every selected code. The four-byte combination table stores up to four
// selected codes, padding unused entries with 0xFF. The original code does
// not branch on allocation failure. This reconstruction likewise relies on
// the target allocation helper.
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void *AllocateMemory_006137B0(std::uint32_t size);

namespace {

constexpr std::uint8_t kUnusedBlendCode = 0xff;

constexpr std::uint8_t kUpperNibbleCodes[15] = {
    0x0c, 0x04, 0x17, 0x00, 0x15, 0x19, 0x1d, 0x08,
    0x16, 0x14, 0x1c, 0x18, 0x1b, 0x1a, 0x1e,
};

void AddBlendCode(std::uint8_t (&combination)[4],
                  std::uint32_t &count,
                  std::uint8_t code) {
    if (count < 4) {
        combination[count++] = code;
    }
}

}  // namespace

void RenderManager::BuildBlendTables() {
    blendMaskTable = static_cast<std::uint32_t *>(
        AllocateMemory_006137B0(0x400));
    blendCombinationTable = reinterpret_cast<std::uint8_t (*)[4]>(
        AllocateMemory_006137B0(0x400));

    for (std::uint32_t index = 0; index < 0x100; ++index) {
        std::uint8_t combination[4] = {
            kUnusedBlendCode,
            kUnusedBlendCode,
            kUnusedBlendCode,
            kUnusedBlendCode,
        };
        std::uint32_t count = 0;

        bool select13 = (index & (1u << 0)) != 0;
        bool select12 = (index & (1u << 1)) != 0;
        bool select10 = (index & (1u << 2)) != 0;
        bool select11 = (index & (1u << 3)) != 0;

        if ((index & (1u << 4)) != 0) {
            select13 = false;
            select12 = false;
        }
        if ((index & (1u << 5)) != 0) {
            select12 = false;
            select10 = false;
        }
        if ((index & (1u << 6)) != 0) {
            select10 = false;
            select11 = false;
        }
        if ((index & (1u << 7)) != 0) {
            select11 = false;
            select13 = false;
        }

        if (select13) {
            AddBlendCode(combination, count, 0x13);
        }
        if (select12) {
            AddBlendCode(combination, count, 0x12);
        }
        if (select10) {
            AddBlendCode(combination, count, 0x10);
        }
        if (select11) {
            AddBlendCode(combination, count, 0x11);
        }

        const std::uint32_t upperCodeIndex = ((index >> 4) & 0x0fu) - 1u;
        if (upperCodeIndex < 15u) {
            AddBlendCode(combination, count, kUpperNibbleCodes[upperCodeIndex]);
        }

        std::uint32_t mask = 0;
        for (std::uint32_t i = 0; i < count; ++i) {
            mask |= 1u << (combination[i] & 0x1fu);
        }

        blendMaskTable[index] = mask;
        blendCombinationTable[index][0] = combination[0];
        blendCombinationTable[index][1] = combination[1];
        blendCombinationTable[index][2] = combination[2];
        blendCombinationTable[index][3] = combination[3];
    }
}

}  // namespace aoe2::pc
