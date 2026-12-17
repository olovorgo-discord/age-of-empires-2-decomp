// Readable 1.0c image target ranges:
//   0x005FC310 through 0x005FC44F
//   0x005FD350 through 0x005FD3BF
//
// 0x005FC310 is the Build AI component constructor. It is a 32-bit x86
// thiscall method with two four-byte stack arguments. Its RET 8 is at
// 0x005FC446, followed by twelve NOP bytes through 0x005FC44F. The constructor
// calls identity constructor 0x005F61B0 with the retail name "Build AI",
// module type 0x3E9, its first argument as the owner ID, and that same first
// argument as the constructor's unread fourth argument.
//
// The constructor initializes the embedded object at +0x0F0 through
// 0x005FD350, leaves +0x1A0 unchanged, and clears +0x1A4. It copies the
// retail empty string at 0x00683CE8 into +0x1A8, then copies the retail
// "None" string at 0x00681364 into +0x2A9, +0x3AA, and +0x4AB. It clears
// the five +0x5AC-series fields and installs vtable 0x006496A4. The direct
// call is at 0x004A6C40.
//
// 0x005FD350 is the embedded list object constructor. It has no stack arguments
// and its RET is at 0x005FD3BD. It calls base constructor 0x005FD640, then
// clears the base link fields at +0x6C and +0x70, clears +0x78, +0x7C,
// +0x80, +0x84, +0x88, +0x9C, +0xA0, and +0xA8, stores -1 at +0x74, +0x8C,
// +0x90, +0x94, +0x98, and +0xA4, clears the byte at +0xAC, and installs
// vtable 0x00649780. Direct calls occur from 0x005FC358 and 0x005FC4C1.
//
// The class and positional field names remain observational. This image has no
// usable RTTI or exported C++ symbols. The +0x1A0 word is not initialized by
// retail code and no default value is invented here.
// Byte-equivalence verification is still pending.

#include "build_ai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kBuildAIModuleTypeId = 0x3E9;
constexpr std::uint32_t kNegativeOne = 0xFFFFFFFFu;
constexpr char kBuildAIName[] = "Build AI";

constexpr char kEmptyText[] = "";
constexpr char kNoneText[] = "None";

void CopyCString(char *destination, const char *source) {
    while ((*destination++ = *source++) != '\0') {
    }
}

} // namespace

BuildAIListComponent *BuildAIListComponent::Construct005FD350() {
    ConAIObject::Construct005FD640();

    vtablePointer = reinterpret_cast<void *>(0x00649780);
    field6C = nullptr;
    field70 = nullptr;
    field78 = 0;
    field7C = 0;
    field80 = 0;
    field84 = 0;
    field88 = 0;
    field9C = 0;
    fieldA0 = 0;
    fieldA8 = 0;
    fieldAC = 0;
    field74 = kNegativeOne;
    field8C = kNegativeOne;
    field90 = kNegativeOne;
    field94 = kNegativeOne;
    field98 = kNegativeOne;
    fieldA4 = kNegativeOne;

    return this;
}

BuildAIComponent *BuildAIComponent::Construct005FC310(std::uint32_t ownerId, std::uint32_t argument008) {
    AIObjectIdentity::Construct005F61B0(kBuildAIName, kBuildAIModuleTypeId, ownerId, ownerId);

    fieldF0.Construct005FD350();
    field1A4 = 0;
    CopyCString(field1A8[0], kEmptyText);
    for (std::size_t index = 1; index < 4; ++index) {
        CopyCString(field1A8[index], kNoneText);
    }
    for (std::uint32_t &field : field5AC) {
        field = 0;
    }
    vtablePointer = reinterpret_cast<void *>(0x006496A4);

    return this;
}

} // namespace aoe2::pc
