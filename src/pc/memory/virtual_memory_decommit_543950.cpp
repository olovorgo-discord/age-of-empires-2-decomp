// Readable 1.0c image target range 0x00543950 through 0x00543970.
//
// The inventory grouping that begins at 0x005438D0 continues through
// 0x00543A00. The preceding routine ends at 0x0054394F, this caller-cleaned
// function ends at 0x00543970, sixteen one-byte padding instructions run through
// 0x0054397F, and the next routine begins at 0x00543980.
//
// This 32-bit x86 function returns zero for a null address or a non-positive
// signed size. Otherwise it calls the KERNEL32.VirtualFree import slot at
// 0x006350E8 with the address, size, and MEM_DECOMMIT (0x4000), and returns
// the imported Boolean result.
//
// Byte-equivalence verification is still pending.

#include "win32_abi.h"

#include <cstdint>

extern "C" std::int32_t PC_WINAPI Import_VirtualFree_006350E8(
    void *address, std::uint32_t size, std::uint32_t freeType);

extern "C" std::int32_t DecommitVirtualMemory_00543950(
    void *address, std::int32_t size) {
    if (address == nullptr || size <= 0) {
        return 0;
    }

    constexpr std::uint32_t kMemDecommit = 0x4000;
    return Import_VirtualFree_006350E8(
        address, static_cast<std::uint32_t>(size), kMemDecommit);
}
