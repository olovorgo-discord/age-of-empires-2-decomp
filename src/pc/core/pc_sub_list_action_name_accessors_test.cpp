// Native behavior coverage for 0x005FE070, 0x005FE190, 0x005FE1A0,
// 0x005FE1B0, and 0x005FE1C0.

#include "sub_list.h"

#include "pc_sub_list_test_virtuals.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kFill = 0xA5;
constexpr std::size_t kDestinationSize = 32;

const char *const actionNames[16] = {
    "None",   "Done", "Wait",  "Search", "Goto",   "Goto2",  "Work",        "Work2",
    "Return", "Turn", "Delay", "Move",   "Attack", "Failed", "Invalidated", "MoveNoSearch",
};

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void Seed(SubList &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kFill);
}

void CheckActionName(SubList &object, std::uint8_t action, const char *expected) {
    unsigned char destination[kDestinationSize];
    std::fill(destination, destination + sizeof(destination), kFill);
    object.m_fieldC = action;
    object.GetActionName_005FE070(destination);

    const std::size_t copiedSize = std::strlen(expected) + 1;
    Check(std::memcmp(destination, expected, copiedSize) == 0, "0x005FE070 copies the selected action name and terminator");
    Check(std::all_of(destination + copiedSize, destination + sizeof(destination), [](unsigned char value) { return value == kFill; }),
          "0x005FE070 leaves every byte after the terminator unchanged");
}

} // namespace

int main() {
    static_assert(offsetof(SubList, m_fieldC) == 0x0C);
    static_assert(offsetof(SubList, m_field20_float) == 0x20);
    static_assert(offsetof(SubList, m_field24_float) == 0x24);
    static_assert(offsetof(SubList, m_field28_float) == 0x28);
    static_assert(offsetof(SubList, m_field3C) == 0x3C);

    SubList object;
    Seed(object);

    for (std::uint8_t action = 0; action < 16; ++action) {
        CheckActionName(object, action, actionNames[action]);
    }
    CheckActionName(object, 16, "Unknown");
    CheckActionName(object, 250, "Unknown");

    Seed(object);
    object.m_field20_float = 12.5f;
    object.m_field24_float = -3.25f;
    object.m_field28_float = 7.75f;
    Check(object.GetField20Float_005FE190() == 12.5f, "0x005FE190 returns the float at +0x20");
    Check(object.GetField24Float_005FE1A0() == -3.25f, "0x005FE1A0 returns the float at +0x24");
    Check(object.GetField28Float_005FE1B0() == 7.75f, "0x005FE1B0 returns the float at +0x28");

    Seed(object);
    object.SetField3C_005FE1C0(0x5C);
    Check(object.m_field3C == 0x5C, "0x005FE1C0 stores its byte argument at +0x3C");
    const auto *objectBytes = reinterpret_cast<const std::uint8_t *>(&object);
    Check(objectBytes[0x3B] == kFill && objectBytes[0x3D] == kFill, "0x005FE1C0 changes only the byte at +0x3C");

    std::cout << "PASS: SubList action-name and field accessors at 0x005FE070 through 0x005FE1CF\n";
    return 0;
}