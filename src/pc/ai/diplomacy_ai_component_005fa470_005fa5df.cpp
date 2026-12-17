// Readable 1.0c image target range
//   0x005FA470 through 0x005FA5DF
//
// Fifteen NOP bytes occupy 0x005FA4D1 through 0x005FA4DF. Two NOP bytes occupy
// 0x005FA4FE through 0x005FA4FF. Fifteen NOP bytes occupy 0x005FA5B1 through
// 0x005FA5BF. Eleven NOP bytes occupy 0x005FA5D5 through 0x005FA5DF.
//
// 0x005FA470 is the first Diplomacy AI component constructor. It is a 32-bit x86
// thiscall method with two four-byte stack arguments. Its RET 8 is at
// 0x005FA4CE. It passes its first argument as the identity owner ID and its
// second argument as identity constructor 0x005F61B0's unread fourth argument.
// It clears +0xF0, installs vtable 0x00649404, writes 0x31 to the ten dwords at
// +0xF4 through +0x11B and the ten dwords at +0x11C through +0x143, writes one
// to the ten bytes at +0x144 through +0x14D, leaves +0x14E and +0x14F
// unchanged, and stores -1 at +0x150.
//
// 0x005FA4E0 is the deleting destructor. Its RET 4 is at 0x005FA4FB. It invokes
// 0x005FA5C0, honors only bit zero of its flags argument, optionally calls
// 0x006137BE, returns this, and cleans four stack bytes.
//
// 0x005FA500 is the alternate Diplomacy AI component constructor. It is a 32-bit
// x86 thiscall method with two four-byte stack arguments. Its RET 8 is at
// 0x005FA5AE. It passes its first argument as the identity owner ID and zero as
// the identity constructor's unread fourth argument. It clears +0xF0, installs
// vtable 0x00649404, and performs ten rounds of guarded reads from one stream
// descriptor. Each round reads four bytes into the next +0xF4-series field,
// four bytes into the next +0x11C-series field, and one byte into the next
// +0x144-series byte through helper 0x00542850. It leaves +0x14E and +0x14F
// unchanged and stores -1 at +0x150.
//
// 0x005FA5C0 is the scalar destructor. It installs vtable 0x00649404, clears
// +0xF0, and jumps to identity scalar destructor 0x005F6250 at 0x005FA5D0.
// Through that destructor it closes the shared history stream according to +0x9C, clears
// +0xA0, and destroys the embedded identity object at +0x04. It preserves the
// +0xF4-series fields, +0x11C-series fields, +0x144-series bytes, +0x14E,
// +0x14F, and +0x150.
//
// The direct first-constructor call is 0x0048A2C8. The direct alternate-
// constructor call is 0x0048A678. The scalar destructor has direct calls at
// 0x005FA4E3 and 0x0048AA11. The vtable entries at 0x00649404 + 0x30 and +0x3C
// point to 0x005FA5E0 and 0x005FA680, which are outside this grouping and are
// not reconstructed here.
//
// The class and positional argument names remain observational. This image has
// no usable RTTI or exported C++ symbols. Any larger retail Diplomacy AI-derived
// fields are not modeled and may begin at or after +0x154.
// Byte-equivalence verification is still pending.

#include "diplomacy_ai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kDiplomacyAIModuleTypeId = 0x3EB;
constexpr std::uint32_t kDiplomacyAIDefaultField = 0x31;
constexpr std::uint32_t kDiplomacyAIField150Value = 0xFFFFFFFFu;
constexpr char kDiplomacyAIName[] = "Diplomacy AI";

} // namespace

DiplomacyAIComponent *DiplomacyAIComponent::Construct005FA470(std::uint32_t ownerId, std::uint32_t argument008) {
    AIObjectIdentity::Construct005F61B0(kDiplomacyAIName, kDiplomacyAIModuleTypeId, ownerId, argument008);

    fieldF0 = nullptr;
    vtablePointer = reinterpret_cast<void *>(0x00649404);
    for (std::size_t index = 0; index < 10; ++index) {
        fieldF4[index] = kDiplomacyAIDefaultField;
        field11C[index] = kDiplomacyAIDefaultField;
        field144[index] = 1;
    }
    field150 = kDiplomacyAIField150Value;
    return this;
}

DiplomacyAIComponent *DiplomacyAIComponent::DeletingDestroy005FA4E0(std::uint32_t deletingFlags) {
    ScalarDestroy005FA5C0();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

DiplomacyAIComponent *DiplomacyAIComponent::Construct005FA500(std::uint32_t ownerId, std::uint32_t streamDescriptor) {
    AIObjectIdentity::Construct005F61B0(kDiplomacyAIName, kDiplomacyAIModuleTypeId, ownerId, 0);

    fieldF0 = nullptr;
    vtablePointer = reinterpret_cast<void *>(0x00649404);
    for (std::size_t index = 0; index < 10; ++index) {
        ReadGuardedBytes_00542850(streamDescriptor, &fieldF4[index], sizeof(fieldF4[index]));
        ReadGuardedBytes_00542850(streamDescriptor, &field11C[index], sizeof(field11C[index]));
        ReadGuardedBytes_00542850(streamDescriptor, &field144[index], sizeof(field144[index]));
    }
    field150 = kDiplomacyAIField150Value;
    return this;
}

void DiplomacyAIComponent::ScalarDestroy005FA5C0() {
    vtablePointer = reinterpret_cast<void *>(0x00649404);
    fieldF0 = nullptr;
    AIObjectIdentity::ScalarDestroy005F6250();
}

} // namespace aoe2::pc
