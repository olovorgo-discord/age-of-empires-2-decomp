// Readable 1.0c image target range
//   0x005F5D90 through 0x005F5DEF
//
// Ten NOP bytes occupy 0x005F5DBA through 0x005F5DBF. Two NOP bytes occupy
// 0x005F5DDE through 0x005F5DDF. Five NOP bytes occupy 0x005F5DEB through
// 0x005F5DEF.
//
// 0x005F5D90 is the Tactical AI component constructor. It is a 32-bit x86
// thiscall method with two four-byte stack arguments and returns with RET 8.
// It captures its first argument in EAX before saving ESI. It then loads its
// second argument into ECX and pushes both arguments. The call to
// 0x005F61B0 therefore receives the retail "TacAI" name, module type 0x3F1,
// this method's first argument as the base owner identifier, and this
// method's second argument as the base constructor's unread fourth argument.
// After the base call it installs vtable 0x00648AE4 at +0x00.
//
// 0x005F5DC0 is the deleting destructor. Its RET 4 occurs at 0x005F5DDB.
// It invokes 0x005F5DE0, honors only bit zero of its flags argument, optionally
// calls 0x006137BE, returns this, and cleans four stack bytes.
//
// 0x005F5DE0 is the scalar destructor. Its JMP 0x005F6250 occurs at 0x005F5DE6.
// It installs vtable 0x00648AE4 and tail-jumps to the identity scalar
// destructor at 0x005F6250. Through that destructor it closes the shared
// history stream according to +0x9C, clears +0xA0, and destroys the embedded
// identity object at +0x04.
//
// The direct callers are the enclosing constructors at 0x0047F69C and
// 0x0047FAB0. The larger retail derived layout beginning at +0xF0 remains pending.
// It is intentionally not represented by this component.
//
// The class name and both positional arguments remain observational. This
// image has no usable RTTI or exported C++ symbols.
// Byte-equivalence verification is still pending.

#include "tactical_ai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kTacticalAIModuleTypeId = 0x3F1;
constexpr char kTacticalAIName[] = "TacAI";

} // namespace

TacticalAIComponent *TacticalAIComponent::Construct005F5D90(std::uint32_t ownerId, std::uint32_t argument008) {
    AIObjectIdentity::Construct005F61B0(kTacticalAIName, kTacticalAIModuleTypeId, ownerId, argument008);
    vtablePointer = reinterpret_cast<void *>(0x00648AE4);
    return this;
}

TacticalAIComponent *TacticalAIComponent::DeletingDestroy005F5DC0(std::uint32_t deletingFlags) {
    ScalarDestroy005F5DE0();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

void TacticalAIComponent::ScalarDestroy005F5DE0() {
    vtablePointer = reinterpret_cast<void *>(0x00648AE4);
    AIObjectIdentity::ScalarDestroy005F6250();
}

} // namespace aoe2::pc
