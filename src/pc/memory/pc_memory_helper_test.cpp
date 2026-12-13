// Behavior tests for 0x00543950 and 0x006139B4.

#include "win32_abi.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

enum class CheckedResult : std::int32_t {
    Failure = 0,
    Success = 7,
    HeapSuccess = 11,
};

struct VirtualFreeCall {
    void *address;
    std::uint32_t size;
    std::uint32_t freeType;
};

struct SmallBlockCall {
    void *header;
    void *pointer;
};

struct HeapFreeCall {
    void *heap;
    std::uint32_t flags;
    void *pointer;
};

std::vector<VirtualFreeCall> virtualFreeCalls;
std::vector<SmallBlockCall> smallBlockCalls;
std::vector<HeapFreeCall> heapFreeCalls;
void *nextSmallBlockHeader = nullptr;

void *processHeapStorage = nullptr;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        std::exit(2);
    }
}

void CheckSamePointer(const void *actual, const void *expected, const char *what) {
    Check(actual == expected, what);
}

} // namespace

extern "C" std::int32_t PC_WINAPI Import_VirtualFree_006350E8(
    void *address, std::uint32_t size, std::uint32_t freeType) {
    virtualFreeCalls.push_back({address, size, freeType});
    return static_cast<std::int32_t>(CheckedResult::Success);
}

extern "C" void *FindSmallBlockHeader_006178C8(void *pointer) {
    smallBlockCalls.push_back({nullptr, pointer});
    return nextSmallBlockHeader;
}

extern "C" void ReleaseSmallBlock_006178F3(void *header, void *pointer) {
    smallBlockCalls.back().header = header;
    static_cast<void>(pointer);
}

extern "C" void *CrtProcessHeap_00679314C = nullptr;

extern "C" std::int32_t PC_WINAPI Import_HeapFree_00635250(
    void *heap, std::uint32_t flags, void *pointer) {
    heapFreeCalls.push_back({heap, flags, pointer});
    return static_cast<std::int32_t>(CheckedResult::HeapSuccess);
}

extern "C" std::int32_t DecommitVirtualMemory_00543950(
    void *address, std::int32_t size);
extern "C" void ReleaseMemory_006139B4(void *pointer);

int main() {
    std::uint8_t addressStorage = 0;
    std::uint8_t pointerStorage = 0;
    std::uint8_t headerStorage = 0;
    void *address = &addressStorage;
    void *pointer = &pointerStorage;
    void *smallBlockHeader = &headerStorage;
    processHeapStorage = address;
    CrtProcessHeap_00679314C = processHeapStorage;

    virtualFreeCalls.clear();
    Check(DecommitVirtualMemory_00543950(nullptr, 0x4000) == 0,
          "null address returns zero without calling VirtualFree");
    Check(virtualFreeCalls.empty(),
          "null address does not call VirtualFree");

    virtualFreeCalls.clear();
    Check(DecommitVirtualMemory_00543950(address, 0) == 0,
          "zero size returns zero without calling VirtualFree");
    Check(DecommitVirtualMemory_00543950(address, -1) == 0,
          "negative size returns zero without calling VirtualFree");
    Check(virtualFreeCalls.empty(),
          "non-positive sizes do not call VirtualFree");

    virtualFreeCalls.clear();
    const std::int32_t decommitResult =
        DecommitVirtualMemory_00543950(address, 0x1234);
    Check(decommitResult == static_cast<std::int32_t>(CheckedResult::Success),
          "valid decommit returns the imported VirtualFree result");
    Check(virtualFreeCalls.size() == 1,
          "valid decommit calls VirtualFree exactly once");
    CheckSamePointer(virtualFreeCalls[0].address, address,
                     "VirtualFree receives the address");
    Check(virtualFreeCalls[0].size == 0x1234,
          "VirtualFree receives the size");
    Check(virtualFreeCalls[0].freeType == 0x4000,
          "VirtualFree receives MEM_DECOMMIT");

    smallBlockCalls.clear();
    heapFreeCalls.clear();
    nextSmallBlockHeader = nullptr;
    ReleaseMemory_006139B4(nullptr);
    Check(smallBlockCalls.empty(),
          "null pointer does not search the small-block heap");
    Check(heapFreeCalls.empty(),
          "null pointer does not call HeapFree");

    smallBlockCalls.clear();
    heapFreeCalls.clear();
    nextSmallBlockHeader = nullptr;
    ReleaseMemory_006139B4(pointer);
    Check(smallBlockCalls.size() == 1,
          "non-null pointer searches the small-block heap once");
    CheckSamePointer(smallBlockCalls[0].pointer, pointer,
                     "small-block search receives the pointer");
    Check(smallBlockCalls[0].header == nullptr,
          "missing header is preserved before HeapFree");
    Check(heapFreeCalls.size() == 1,
          "missing header calls HeapFree once");
    CheckSamePointer(heapFreeCalls[0].heap, processHeapStorage,
                     "HeapFree receives the CRT process heap");
    Check(heapFreeCalls[0].flags == 0, "HeapFree receives zero flags");
    CheckSamePointer(heapFreeCalls[0].pointer, pointer,
                     "HeapFree receives the pointer");

    smallBlockCalls.clear();
    heapFreeCalls.clear();
    nextSmallBlockHeader = smallBlockHeader;
    ReleaseMemory_006139B4(pointer);
    Check(smallBlockCalls.size() == 1,
          "managed pointer searches the small-block heap once");
    CheckSamePointer(smallBlockCalls[0].header, smallBlockHeader,
                     "small-block release receives the header first");
    CheckSamePointer(smallBlockCalls[0].pointer, pointer,
                     "small-block release receives the pointer second");
    Check(heapFreeCalls.empty(),
          "managed pointer does not call HeapFree");

    std::cout << "PASS: PC memory helpers 0x00543950 and 0x006139B4\n";
    return 0;
}
