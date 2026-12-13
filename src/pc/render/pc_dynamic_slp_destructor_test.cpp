// Behavior test for the dynamically generated SLP destructor at 0x004DB110
// and its frame cleanup helper at 0x004DC160.

#include "render.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace {

enum class EventKind : std::uint8_t {
    Release,
    Decommit,
    Free,
};

struct Event {
    EventKind kind;
    void *pointer;
    std::uint32_t size;

    friend bool operator==(const Event &left, const Event &right) {
        return left.kind == right.kind && left.pointer == right.pointer && left.size == right.size;
    }
};

constexpr int kMismatch = 2;

std::vector<Event> events;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        std::exit(kMismatch);
    }
}

void VerifyLayoutContracts() {
    static_assert(sizeof(aoe2::pc::DynamicSlpFrame) == 0x14);
    static_assert(offsetof(aoe2::pc::DynamicSlpFrame, resource00c) == 0x0c);
    static_assert(offsetof(aoe2::pc::DynamicSlpFrame, resource010) == 0x10);

    static_assert(offsetof(aoe2::pc::DynamicSlp, frameArray) == 0x08);
    static_assert(offsetof(aoe2::pc::DynamicSlp, frameCount) == 0x18);
}

void ResetEvents() {
    events.clear();
}

void CheckEvents(const std::vector<Event> &expected) {
    Check(events == expected, "exact destructor event sequence");
    if (events != expected) {
        std::cerr << "actual " << events.size() << " events, expected " << expected.size() << '\n';
        const std::size_t count = events.size() < expected.size() ? events.size() : expected.size();
        for (std::size_t index = 0; index < count; ++index) {
            if (!(events[index] == expected[index])) {
                std::cerr << "first mismatch at " << index << '\n';
                break;
            }
        }
        std::exit(kMismatch);
    }
}

} // namespace

extern "C" void ReleaseMemory_006139B4(void *pointer) {
    events.push_back({EventKind::Release, pointer, 0});
}

extern "C" std::int32_t DecommitVirtualMemory_00543950(
    void *address, std::uint32_t size) {
    events.push_back({EventKind::Decommit, address, size});
    return 0;
}

extern "C" void FreeMemory_006137BE(void *pointer) {
    events.push_back({EventKind::Free, pointer, 0});
}

int main() {
    VerifyLayoutContracts();

    std::uint8_t allocationA = 0;
    std::uint8_t allocationB = 0;
    std::uint8_t allocationC = 0;

    aoe2::pc::DynamicSlp dynamicSlp{};

    dynamicSlp.format = 1;
    dynamicSlp.allocation = &allocationA;
    dynamicSlp.frameArray = nullptr;
    ResetEvents();
    dynamicSlp.Destroy();
    CheckEvents({
        {EventKind::Release, &allocationA, 0},
    });

    dynamicSlp = {};
    dynamicSlp.format = 0;
    dynamicSlp.allocationSize = 0x4000;
    dynamicSlp.allocation = &allocationB;
    dynamicSlp.frameArray = nullptr;
    ResetEvents();
    dynamicSlp.Destroy();
    CheckEvents({
        {EventKind::Decommit, &allocationB, 0x4000},
    });

    dynamicSlp = {};
    dynamicSlp.format = 2;
    dynamicSlp.allocation = &allocationC;
    dynamicSlp.frameArray = nullptr;
    ResetEvents();
    dynamicSlp.Destroy();
    CheckEvents({});

    dynamicSlp = {};
    dynamicSlp.format = 1;
    dynamicSlp.allocation = nullptr;
    dynamicSlp.frameArray = nullptr;
    ResetEvents();
    dynamicSlp.Destroy();
    CheckEvents({});

    aoe2::pc::DynamicSlpFrame firstFrame{};
    aoe2::pc::DynamicSlpFrame secondFrame{};
    std::uint8_t firstResource00c = 0;
    std::uint8_t firstResource010 = 0;
    std::uint8_t secondResource00c = 0;
    std::uint8_t secondResource010 = 0;
    firstFrame.resource00c = &firstResource00c;
    firstFrame.resource010 = &firstResource010;
    secondFrame.resource00c = &secondResource00c;
    secondFrame.resource010 = &secondResource010;

    aoe2::pc::DynamicSlpFrame *frameArray[2] = {&firstFrame, &secondFrame};

    dynamicSlp = {};
    dynamicSlp.format = 1;
    dynamicSlp.allocation = &allocationA;
    dynamicSlp.frameArray = frameArray;
    dynamicSlp.frameCount = 2;
    ResetEvents();
    dynamicSlp.Destroy();

    Check(frameArray[0] == &firstFrame, "first frame array entry is not cleared");
    Check(frameArray[1] == &secondFrame, "second frame array entry is not cleared");
    Check(firstFrame.resource00c == &firstResource00c, "first frame resource at +0x0C is not cleared");
    Check(firstFrame.resource010 == &firstResource010, "first frame resource at +0x10 is not cleared");
    Check(secondFrame.resource00c == &secondResource00c, "second frame resource at +0x0C is not cleared");
    Check(secondFrame.resource010 == &secondResource010, "second frame resource at +0x10 is not cleared");
    CheckEvents({
        {EventKind::Release, &allocationA, 0},
        {EventKind::Free, &firstResource00c, 0},
        {EventKind::Free, &firstResource010, 0},
        {EventKind::Free, &firstFrame, 0},
        {EventKind::Free, &secondResource00c, 0},
        {EventKind::Free, &secondResource010, 0},
        {EventKind::Free, &secondFrame, 0},
        {EventKind::Free, frameArray, 0},
    });

    dynamicSlp = {};
    aoe2::pc::DynamicSlpFrame *nullFrames[1] = {nullptr};
    dynamicSlp.frameArray = nullFrames;
    dynamicSlp.frameCount = 1;
    ResetEvents();
    dynamicSlp.Destroy();
    Check(nullFrames[0] == nullptr, "null frame-array entry is not cleared");
    CheckEvents({
        {EventKind::Free, nullFrames, 0},
    });

    dynamicSlp = {};
    dynamicSlp.frameArray = frameArray;
    dynamicSlp.frameCount = 0;
    ResetEvents();
    dynamicSlp.Destroy();
    CheckEvents({
        {EventKind::Free, frameArray, 0},
    });

    dynamicSlp = {};
    dynamicSlp.frameArray = frameArray;
    dynamicSlp.frameCount = -1;
    ResetEvents();
    dynamicSlp.Destroy();
    CheckEvents({
        {EventKind::Free, frameArray, 0},
    });

    dynamicSlp = {};
    dynamicSlp.frameArray = nullptr;
    dynamicSlp.frameCount = 3;
    ResetEvents();
    dynamicSlp.Destroy();
    CheckEvents({});

    std::cout << "PASS: dynamically generated SLP destructor 0x004DB110\n";
    return 0;
}
