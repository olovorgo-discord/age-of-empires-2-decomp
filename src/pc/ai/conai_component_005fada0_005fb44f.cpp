// Readable 1.0c image target range
//   0x005FADA0 through 0x005FB44F
//
// Fourteen NOP bytes occupy 0x005FAE92 through 0x005FAE9F. Two NOP bytes occupy
// 0x005FAEBE and 0x005FAEBF. Thirteen NOP bytes occupy 0x005FB3C3 through
// 0x005FB3CF.
//
// 0x005FADA0 is the first ConAI component constructor. It is a 32-bit x86
// thiscall constructor with two four-byte stack arguments. Its RET 8 is at
// 0x005FAE8F. It passes its first argument to identity constructor
// 0x005F61B0 as the owner ID and its second argument as that constructor's
// unread fourth argument. It then clears the two signed list counts at +0xF0 and
// +0x174, constructs the two inline 0x80-byte ConAI objects at +0xF4 and
// +0x178 through helper 0x005FC160, installs vtable 0x006494C4, restores the
// first object's +0x6C and +0x70 fields to point back to itself and the second
// object's +0x6C and +0x70 fields to point back to itself, stores -1.0f at
// +0x2FC, +0x300, and +0x304, stores -1 at +0x308 and +0x30C, stores zero at
// +0x310, and writes one terminator byte to +0x1F8. Helper 0x005FC160
// installs inline-object vtable 0x006495A0 on each 0x80-byte object.
//
// 0x005FAEA0 is the ConAI deleting destructor. Its RET 4 is at 0x005FAEBB.
// It calls scalar destructor 0x005FB3D0, tests only bit zero of its flags
// argument, optionally calls free-memory helper 0x006137BE, and returns the
// object.
//
// 0x005FB3D0 is the ConAI scalar destructor. The alternate constructor ends at
// 0x005FB3C0. It installs vtable 0x006494C4,
// calls first-list cleanup helper 0x005FC0C0 only when the signed count at
// +0xF0 is greater than zero, calls second-list cleanup helper 0x005FC110
// unconditionally, and then tail-transfers to identity scalar destructor
// 0x005F6250 at 0x005FB43B. The cleanup helpers reset the relevant list objects and clear
// their counts. Any earlier fields preserved by those helpers remain outside this
// component slice.
//
// The larger alternate constructor at 0x005FAEC0 and its 39 calls to guarded-
// read helper 0x00542850 are not reconstructed in this source yet. They
// remain the next ConAI slice.
//
// The direct enclosing constructor call is 0x004A60BF from wrapper 0x004A60B0.
// After that call, the wrapper clears the field at +0x314 and installs outer
// vtable 0x00639E84. The alternate constructor is called at 0x004A610F from
// wrapper 0x004A6100, which performs the same +0x314 clear and outer-vtable
// install. Those calls fix the reconstructed ConAI component size at 0x314
// bytes. The wrapper's field at +0x314 is outside this component slice. The
// scalar destructor has direct calls at 0x005FAEA3 and 0x004AA11.
//
// The class and positional field names remain observational. This image has no
// usable RTTI or exported C++ symbols.
// Byte-equivalence verification is still pending.

#include "conai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kConAIModuleTypeId = 0x3EA;
constexpr char kConAIName[] = "ConAI";
constexpr std::uint32_t kConAIDestroyedListMarker = 0xFFFFFFFFu;

} // namespace

ConAIComponent *ConAIComponent::Construct005FADA0(std::uint32_t ownerId, std::uint32_t argument008) {
    AIObjectIdentity::Construct005F61B0(kConAIName, kConAIModuleTypeId, ownerId, argument008);

    fieldF0 = 0;
    ConstructConAIObject_005FC160(&fieldF4);

    field174 = 0;
    ConstructConAIObject_005FC160(&field178);

    fieldF4.field74 = nullptr;
    fieldF4.field78 = nullptr;
    fieldF4.field7C = nullptr;
    fieldF4.field6C = &fieldF4;
    fieldF4.field70 = &fieldF4;

    field178.field74 = nullptr;
    field178.field78 = nullptr;
    field178.field7C = nullptr;
    field178.field6C = &field178;
    field178.field70 = &field178;

    field2FC = -1.0f;
    field300 = -1.0f;
    field304 = -1.0f;
    field308 = kConAIDestroyedListMarker;
    field30C = kConAIDestroyedListMarker;
    field310 = 0;

    vtablePointer = reinterpret_cast<void *>(0x006494C4);
    field1F8[0] = '\0';
    return this;
}

ConAIComponent *ConAIComponent::DeletingDestroy005FAEA0(std::uint32_t deletingFlags) {
    ScalarDestroy005FB3D0();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

void ConAIComponent::ScalarDestroy005FB3D0() {
    vtablePointer = reinterpret_cast<void *>(0x006494C4);

    if (fieldF0 > 0) {
        DestroyFirstConAIList_005FC0C0(this);
    }
    DestroySecondConAIList_005FC110(this);

    AIObjectIdentity::ScalarDestroy005F6250();
}

} // namespace aoe2::pc
