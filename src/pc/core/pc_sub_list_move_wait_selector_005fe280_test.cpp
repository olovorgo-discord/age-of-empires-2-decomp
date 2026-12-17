// Native behavior coverage for the Move-or-Wait selector at 0x005FE280.

#include "sub_list.h"

#include "pc_sub_list_test_virtuals.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

namespace {

constexpr std::uint8_t kWait = 2;
constexpr std::uint8_t kMove = 11;
constexpr std::uint8_t kFill = 0xA5;

struct SetActionEvent {
    SubList *self;
    std::int32_t action;
};

std::vector<SetActionEvent> setActionEvents;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        std::exit(2);
    }
}

void Seed(SubList &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kFill);
    setActionEvents.clear();
}

void Select(SubList &object, std::uint8_t argument, std::int32_t expectedAction, const char *what) {
    setActionEvents.clear();
    object.SelectMoveOrWait_005FE280(argument);
    Check(setActionEvents.size() == 1, what);
    Check(setActionEvents[0].self == &object, what);
    Check(setActionEvents[0].action == expectedAction, what);
}

} // namespace

extern "C" {

void CallSubListSetAction_005FE2D0(SubList *self, std::int32_t action) {
    setActionEvents.push_back({self, action});
}

} // extern "C"

int main() {
    static_assert(offsetof(SubList, m_field20) == 0x20);
    static_assert(offsetof(SubList, m_field24) == 0x24);

    SubList object;
    constexpr float nan = std::numeric_limits<float>::quiet_NaN();

    Seed(object);
    object.m_field20_float = -1.0f;
    object.m_field24_float = -1.0f;
    Select(object, 0, kWait, "0x005FE280 sends Wait when its argument is false");

    Seed(object);
    object.m_field20_float = -0.0f;
    object.m_field24_float = 0.0f;
    Select(object, 1, kMove, "0x005FE280 treats negative zero as nonnegative");

    Seed(object);
    object.m_field20_float = 1.0f;
    object.m_field24_float = 1.0f;
    Select(object, 1, kMove, "0x005FE280 sends Move for two positive fields");

    Seed(object);
    object.m_field20_float = -1.0f;
    object.m_field24_float = 1.0f;
    Select(object, 1, kWait, "0x005FE280 sends Wait for a negative field at +0x20");

    Seed(object);
    object.m_field20_float = 1.0f;
    object.m_field24_float = -1.0f;
    Select(object, 1, kWait, "0x005FE280 sends Wait for a negative field at +0x24");

    Seed(object);
    object.m_field20_float = nan;
    object.m_field24_float = 1.0f;
    Select(object, 1, kWait, "0x005FE280 sends Wait for NaN at +0x20");

    Seed(object);
    object.m_field20_float = 1.0f;
    object.m_field24_float = nan;
    Select(object, 1, kWait, "0x005FE280 sends Wait for NaN at +0x24");

    Seed(object);
    object.m_field20_float = nan;
    object.m_field24_float = nan;
    Select(object, 1, kWait, "0x005FE280 sends Wait for NaN at both compared fields");

    std::cout << "PASS: SubList Move-or-Wait selector at 0x005FE280\n";
    return 0;
}
