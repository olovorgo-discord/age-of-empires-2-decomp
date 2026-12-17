// Readable 1.0c image target range
//   0x0048A030 through 0x0048A11F
//
// Two NOP bytes occupy 0x0048A06E through 0x0048A06F. Two NOP bytes occupy
// 0x0048A08E through 0x0048A08F. Eleven NOP bytes occupy 0x0048A105 through
// 0x0048A10F. Five NOP bytes occupy 0x0048A11B through 0x0048A11F.
//
// 0x0048A030 is the first Resource AI component constructor. It is a 32-bit x86
// thiscall method with six four-byte stack arguments. Its RET 0x18 is at
// 0x0048A06B. It passes its first argument as the identity owner ID and its
// second argument as the identity constructor's unread fourth argument. After
// the identity constructor returns, it stores that same second argument at
// +0xF4, stores zero at +0xF0, and does not read its own third through sixth
// arguments. It supplies the retail "Resource AI" name and module type 0x3EF
// to identity constructor 0x005F61B0, then installs vtable 0x0063996C.
//
// 0x0048A090 is the second Resource AI component constructor. It is also a
// 32-bit x86 thiscall method with two four-byte stack arguments. Its RET 8 is at
// 0x0048A102. It passes its first argument as the identity owner ID and zero as
// the identity constructor's unread fourth argument. It supplies the retail
// "ResAI" name and module type 0x3EF. It stores zero at +0xF0 and installs
// vtable 0x0063996C before passing its second argument as the stream
// descriptor, the address of +0xF4 as the destination, and byte count four to
// guarded-read helper 0x00542850. It establishes an SEH frame around the helper
// call and restores the frame afterward.
//
// 0x0048A070 is the deleting destructor. Its RET 4 is at 0x0048A08B. It invokes
// 0x0048A110, honors only bit zero of its flags argument, optionally calls
// 0x006137BE, returns this, and cleans four stack bytes.
//
// 0x0048A110 is the scalar destructor. Its JMP 0x005F6250 is at 0x0048A116. It
// installs vtable 0x0063996C and tail-jumps to the identity scalar destructor.
// Through that destructor it closes the shared history stream according to
// +0x9C, clears +0xA0, and destroys the embedded identity object at +0x04. It
// preserves +0xF0 and +0xF4.
//
// The direct first-constructor call is 0x0048A30E. The direct second-constructor
// call is 0x0048A6AE. The scalar destructor has direct calls at 0x0048A073 and
// 0x0048A9E1. The component model reserves the observed fields at +0xF0 and
// +0xF4. Larger retail Resource AI-derived fields are not modeled and may begin at or after
// +0xF8.
//
// The class and positional argument names remain observational. This image has no
// usable RTTI or exported C++ symbols.
// Byte-equivalence verification is still pending.

#include "resource_ai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kResourceAIModuleTypeId = 0x3EF;
constexpr char kResourceAIName[] = "Resource AI";
constexpr char kAbbreviatedResourceAIName[] = "ResAI";

} // namespace

ResourceAIComponent *ResourceAIComponent::Construct0048A030(std::uint32_t ownerId, std::uint32_t fieldF4Value, std::uint32_t unreadArgument00C,
                                                            std::uint32_t unreadArgument010, std::uint32_t unreadArgument014,
                                                            std::uint32_t unreadArgument018) {
    AIObjectIdentity::Construct005F61B0(kResourceAIName, kResourceAIModuleTypeId, ownerId, fieldF4Value);

    fieldF0 = nullptr;
    fieldF4 = fieldF4Value;
    vtablePointer = reinterpret_cast<void *>(0x0063996C);
    return this;
}

ResourceAIComponent *ResourceAIComponent::DeletingDestroy0048A070(std::uint32_t deletingFlags) {
    ScalarDestroy0048A110();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

ResourceAIComponent *ResourceAIComponent::Construct0048A090(std::uint32_t ownerId, std::uint32_t fieldF4StreamDescriptor) {
    AIObjectIdentity::Construct005F61B0(kAbbreviatedResourceAIName, kResourceAIModuleTypeId, ownerId, 0);

    fieldF0 = nullptr;
    vtablePointer = reinterpret_cast<void *>(0x0063996C);
    ReadGuardedBytes_00542850(fieldF4StreamDescriptor, &fieldF4, sizeof(fieldF4));
    return this;
}

void ResourceAIComponent::ScalarDestroy0048A110() {
    vtablePointer = reinterpret_cast<void *>(0x0063996C);
    AIObjectIdentity::ScalarDestroy005F6250();
}

} // namespace aoe2::pc
