// Readable 1.0c image target range:
//   0x005FE280 through 0x005FE2CF
//
// 0x005FE280 is slot +0x1C of the derived SubList vtable at 0x006499EC.
// It takes one low-byte argument and calls slot +0x5C, the action setter at
// 0x005FE2D0. The recovered action table maps values 2 and 11 to "Wait" and
// "Move" respectively.
//
// The original uses FCOMP DWORD PTR [0x006355C8] with the status-word carry
// bit. The constant is 0.0f, and the comparison allows negative zero while
// rejecting values less than zero and unordered values. C++'s ordered
// isgreaterequal comparison preserves these classes.
// Byte-equivalence verification is still pending.

#include "sub_list.h"

#include <cmath>

void SubList::SelectMoveOrWait_005FE280(std::uint8_t argument) {
    const bool canMove = argument != 0 && std::isgreaterequal(m_field20_float, 0.0f) && std::isgreaterequal(m_field24_float, 0.0f);
    CallSubListSetAction_005FE2D0(this, canMove ? 11 : 2);
}
