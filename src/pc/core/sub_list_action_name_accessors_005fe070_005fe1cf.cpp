// Readable 1.0c image target range:
//   0x005FE070 through 0x005FE1CF
//
// 0x005FE070 is the PC counterpart of SubList::func_0013C260. It is a
// 32-bit x86 thiscall method with one four-byte destination argument. The
// routine reads the unsigned action byte at +0x0C. Values zero through
// fifteen index a sixteen-entry jump table embedded at 0x005FE148. Larger
// values select "Unknown".
//
// The selected source address resolves to this retail order:
// "None", "Done", "Wait", "Search", "Goto", "Goto2", "Work", "Work2",
// "Return", "Turn", "Delay", "Move", "Attack", "Failed", "Invalidated",
// and "MoveNoSearch". The method does not call a helper. It scans the
// selected string for its terminator, copies the string plus terminator in
// four-byte chunks, then copies the remaining bytes. Bytes after the
// terminator are left unchanged. No destination-size bound is present.
//
// 0x005FE190, 0x005FE1A0, and 0x005FE1B0 return the floats at +0x20,
// +0x24, and +0x28. 0x005FE1C0 stores its low byte argument at +0x3C and
// removes four stack bytes. All names remain observational. Byte-equivalence verification is still pending.

#include "sub_list.h"

#include <cstring>

namespace {

const char *const kActionNames[16] = {
    "None",   "Done", "Wait",  "Search", "Goto",   "Goto2",  "Work",        "Work2",
    "Return", "Turn", "Delay", "Move",   "Attack", "Failed", "Invalidated", "MoveNoSearch",
};

void CopySelectedActionName(void *destination, const char *source) {
    const std::size_t lengthIncludingTerminator = std::strlen(source) + 1;
    std::memcpy(destination, source, lengthIncludingTerminator);
}

} // namespace

void SubList::GetActionName_005FE070(void *destination) {
    const char *selectedName = "Unknown";
    if (m_fieldC <= 15) {
        selectedName = kActionNames[m_fieldC];
    }

    CopySelectedActionName(destination, selectedName);
}

float SubList::GetField20Float_005FE190() {
    return m_field20_float;
}

float SubList::GetField24Float_005FE1A0() {
    return m_field24_float;
}

float SubList::GetField28Float_005FE1B0() {
    return m_field28_float;
}

void SubList::SetField3C_005FE1C0(std::uint8_t value) {
    m_field3C = value;
}