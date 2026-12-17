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
// 0x005FAEC0 is the alternate ConAI component constructor. It is also a
// thiscall constructor with two four-byte stack arguments. Like the first
// constructor, its first argument becomes the shared identity object's owner
// identifier. Its second argument is the stream descriptor used by guarded-read
// helper 0x00542850. The machine code contains 39 guarded-read call sites: eight fixed
// prologue reads, fifteen first-list sites, the second-list-count site, and
// fifteen sites inside each second-list item. Both item readers deserialize a
// length-and-byte text into a 0x100-byte stack buffer, append its explicit
// terminator, read thirteen additional dwords, allocate one 0x80-byte
// object through 0x006137B0, construct it through 0x005FC1B0, and invoke
// 0x005FC2B0, 0x005FC2C0, 0x005FC300, 0x004392D0, 0x005CA680, and 0x005FD870.
// The alternate constructor does not bound either serialized text length.
//
// The item links are now directional evidence. For each appended item, the new
// item's +0x6C field is the relevant inline sentinel and its +0x70 field is the
// previous newest item. The previous newest item's +0x6C field becomes the new
// item, while the sentinel's +0x70 field also becomes the new item. Thus the
// cleanup traversal starts at the sentinel's oldest link at +0x6C and follows
// each item's older-to-newer link at +0x6C back to the sentinel. The sentinel's
// +0x6C field retains the oldest item. The lower-level meanings of these positional list fields remain
// unknown.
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

ConAIComponent *ConAIComponent::Construct005FAEC0(std::uint32_t ownerId, std::uint32_t streamDescriptor) {
    AIObjectIdentity::Construct005F61B0(kConAIName, kConAIModuleTypeId, ownerId, 0);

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

    std::uint32_t textLength = 0;
    ReadGuardedBytes_00542850(streamDescriptor, &fieldF0, sizeof(fieldF0));
    ReadGuardedBytes_00542850(streamDescriptor, &textLength, sizeof(textLength));
    ReadGuardedBytes_00542850(streamDescriptor, field1F8, textLength);
    field1F8[textLength] = '\0';
    ReadGuardedBytes_00542850(streamDescriptor, &field2FC, sizeof(field2FC));
    ReadGuardedBytes_00542850(streamDescriptor, &field300, sizeof(field300));
    ReadGuardedBytes_00542850(streamDescriptor, &field304, sizeof(field304));
    ReadGuardedBytes_00542850(streamDescriptor, &field308, sizeof(field308));
    ReadGuardedBytes_00542850(streamDescriptor, &field30C, sizeof(field30C));
    char local110[0x100];

    for (std::int32_t index = 0; index < fieldF0; ++index) {
        std::uint32_t local12c = 0;
        std::uint32_t local138 = 0;
        std::uint32_t local130 = 0;
        std::uint32_t local150 = 0;
        std::uint32_t local134 = 0;
        std::uint32_t local124 = 0;
        std::uint32_t local13c = 0;
        std::uint32_t local120 = 0;
        std::uint32_t local144 = 0;
        std::uint32_t local128 = 0;
        std::uint32_t local14c = 0;
        std::uint32_t local148 = 0;
        std::uint32_t local140 = 0;

        ReadGuardedBytes_00542850(streamDescriptor, &textLength, sizeof(textLength));
        ReadGuardedBytes_00542850(streamDescriptor, local110, textLength);
        local110[textLength] = '\0';
        ReadGuardedBytes_00542850(streamDescriptor, &local12c, sizeof(local12c));
        ReadGuardedBytes_00542850(streamDescriptor, &local138, sizeof(local138));
        ReadGuardedBytes_00542850(streamDescriptor, &local130, sizeof(local130));
        ReadGuardedBytes_00542850(streamDescriptor, &local150, sizeof(local150));
        ReadGuardedBytes_00542850(streamDescriptor, &local134, sizeof(local134));
        ReadGuardedBytes_00542850(streamDescriptor, &local124, sizeof(local124));
        ReadGuardedBytes_00542850(streamDescriptor, &local13c, sizeof(local13c));
        ReadGuardedBytes_00542850(streamDescriptor, &local120, sizeof(local120));
        ReadGuardedBytes_00542850(streamDescriptor, &local144, sizeof(local144));
        ReadGuardedBytes_00542850(streamDescriptor, &local128, sizeof(local128));
        ReadGuardedBytes_00542850(streamDescriptor, &local14c, sizeof(local14c));
        ReadGuardedBytes_00542850(streamDescriptor, &local148, sizeof(local148));
        ReadGuardedBytes_00542850(streamDescriptor, &local140, sizeof(local140));

        void *storage = AllocateMemory_006137B0(sizeof(ConAIObject));
        ConAIObject *object = static_cast<ConAIObject *>(storage);
        object = ConstructSerializedConAIObject_005FC1B0(object, local150, local134, local124, local13c, local120, local144, local12c, local110);
        SetConAIObjectField74_005FC2B0(object, local14c);
        SetConAIObjectField78_005FC2C0(object, local148);
        SetConAIObjectField7C_005FC300(object, local140);
        CallConAIObjectMethod_004392D0(object, local138);
        CallConAIObjectMethod_005CA680(object, local130);
        CallConAIObjectMethod_005FD870(object, local128);

        object->field6C = &fieldF4;
        ConAIObject *previous = static_cast<ConAIObject *>(fieldF4.field70);
        object->field70 = previous;
        previous->field6C = object;
        fieldF4.field70 = object;
    }

    ReadGuardedBytes_00542850(streamDescriptor, &field174, sizeof(field174));

    for (std::int32_t index = 0; index < field174; ++index) {
        std::uint32_t local128 = 0;
        std::uint32_t local120 = 0;
        std::uint32_t local144 = 0;
        std::uint32_t local150 = 0;
        std::uint32_t local14c = 0;
        std::uint32_t local148 = 0;
        std::uint32_t local140 = 0;
        std::uint32_t local13c = 0;
        std::uint32_t local138 = 0;
        std::uint32_t local130 = 0;
        std::uint32_t local12c = 0;
        std::uint32_t local134 = 0;
        std::uint32_t local124 = 0;

        ReadGuardedBytes_00542850(streamDescriptor, &textLength, sizeof(textLength));
        ReadGuardedBytes_00542850(streamDescriptor, local110, textLength);
        local110[textLength] = '\0';
        ReadGuardedBytes_00542850(streamDescriptor, &local128, sizeof(local128));
        ReadGuardedBytes_00542850(streamDescriptor, &local120, sizeof(local120));
        ReadGuardedBytes_00542850(streamDescriptor, &local144, sizeof(local144));
        ReadGuardedBytes_00542850(streamDescriptor, &local150, sizeof(local150));
        ReadGuardedBytes_00542850(streamDescriptor, &local14c, sizeof(local14c));
        ReadGuardedBytes_00542850(streamDescriptor, &local148, sizeof(local148));
        ReadGuardedBytes_00542850(streamDescriptor, &local140, sizeof(local140));
        ReadGuardedBytes_00542850(streamDescriptor, &local138, sizeof(local138));
        ReadGuardedBytes_00542850(streamDescriptor, &local130, sizeof(local130));
        ReadGuardedBytes_00542850(streamDescriptor, &local12c, sizeof(local12c));
        ReadGuardedBytes_00542850(streamDescriptor, &local134, sizeof(local134));
        ReadGuardedBytes_00542850(streamDescriptor, &local124, sizeof(local124));
        ReadGuardedBytes_00542850(streamDescriptor, &local13c, sizeof(local13c));

        void *storage = AllocateMemory_006137B0(sizeof(ConAIObject));
        ConAIObject *object = static_cast<ConAIObject *>(storage);
        object = ConstructSerializedConAIObject_005FC1B0(object, local150, local14c, local148, local140, local138, local130, local128, local110);
        SetConAIObjectField74_005FC2B0(object, local134);
        SetConAIObjectField78_005FC2C0(object, local124);
        SetConAIObjectField7C_005FC300(object, local13c);
        CallConAIObjectMethod_004392D0(object, local120);
        CallConAIObjectMethod_005CA680(object, local144);
        CallConAIObjectMethod_005FD870(object, local12c);

        object->field6C = &field178;
        ConAIObject *previous = static_cast<ConAIObject *>(field178.field70);
        object->field70 = previous;
        previous->field6C = object;
        field178.field70 = object;
    }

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
