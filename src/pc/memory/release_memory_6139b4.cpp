// Readable 1.0c image target range 0x006139B4 through 0x006139E2.
//
// The inventory grouping is 0x006139B4 through 0x006139E4. An INT3 byte at
// 0x006139E3 separates this routine from the next routine at 0x006139E4.
//
// This 32-bit x86 caller-cleaned release function ignores a null pointer. For a
// non-null pointer it calls the small-block-header search at 0x006178C8. A
// non-null result dispatches to the small-block release at 0x006178F3 with the
// header first and the original pointer second. A null result reads the CRT
// process-heap handle from 0x0079314C and calls the KERNEL32.HeapFree import
// slot at 0x00635250 with flags zero.
//
// Byte-equivalence verification is still pending. 0x006178C8 and 0x006178F3
// remain target-specific helpers rather than fully reconstructed routines.

#include "win32_abi.h"

#include <cstdint>

extern "C" void *FindSmallBlockHeader_006178C8(void *pointer);
extern "C" void ReleaseSmallBlock_006178F3(void *header, void *pointer);
extern "C" void *CrtProcessHeap_00679314C;

extern "C" std::int32_t PC_WINAPI Import_HeapFree_00635250(
    void *heap, std::uint32_t flags, void *pointer);

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    if (pointer == nullptr) {
        return;
    }

    void *smallBlockHeader = FindSmallBlockHeader_006178C8(pointer);
    if (smallBlockHeader != nullptr) {
        ReleaseSmallBlock_006178F3(smallBlockHeader, pointer);
        return;
    }

    static_cast<void>(
        Import_HeapFree_00635250(CrtProcessHeap_00679314C, 0, pointer));
}
