// Readable 1.0c image target range
//   0x005F6FA0 through 0x005F6FFF
//
// Six NOP bytes occupy 0x005F6FCA through 0x005F6FCF. Two NOP bytes occupy
// 0x005F6FEE through 0x005F6FEF. Five NOP bytes occupy 0x005F6FFB through
// 0x005F6FFF.
//
// 0x005F6FA0 is the InfAI component constructor. It is a 32-bit x86 thiscall
// method with two four-byte stack arguments and returns with RET 8. It
// captures its first argument in EAX before saving ESI. It then loads its
// second argument into ECX and pushes both arguments. The call to 0x005F61B0
// therefore receives the retail "InfAI" name, module type 0x3ED, this
// method's first argument as the base owner identifier, and this method's
// second argument as the base constructor's unread fourth argument. After the
// base call it installs vtable 0x00649100 at +0x00.
//
// 0x005F6FD0 is the deleting destructor. Its RET 4 occurs at 0x005F6FEB.
// It invokes 0x005F6FF0, honors only bit zero of its flags argument, optionally
// calls 0x006137BE, returns this, and cleans four stack bytes.
//
// 0x005F6FF0 is the scalar destructor. Its JMP 0x005F6250 occurs at
// 0x005F6FF6. It installs vtable 0x00649100 and tail-jumps to the identity
// scalar destructor at 0x005F6250. Through that destructor it closes the
// shared history stream according to +0x9C, clears +0xA0, and destroys the
// embedded identity object at +0x04.
//
// The direct callers are the enclosing constructors at 0x0048F31C and
// 0x0048FA00. The larger retail derived layout beginning at +0xF0 remains pending.
// It is intentionally not represented by this component.
//
// The class name and both positional arguments remain observational. This image
// has no usable RTTI or exported C++ symbols.
// Byte-equivalence verification is still pending.

#include "inf_ai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kInfAIModuleTypeId = 0x3ED;
constexpr char kInfAIName[] = "InfAI";

} // namespace

InfAIComponent *InfAIComponent::Construct005F6FA0(std::uint32_t ownerId, std::uint32_t argument008) {
    AIObjectIdentity::Construct005F61B0(kInfAIName, kInfAIModuleTypeId, ownerId, argument008);
    vtablePointer = reinterpret_cast<void *>(0x00649100);
    return this;
}

InfAIComponent *InfAIComponent::DeletingDestroy005F6FD0(std::uint32_t deletingFlags) {
    ScalarDestroy005F6FF0();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

void InfAIComponent::ScalarDestroy005F6FF0() {
    vtablePointer = reinterpret_cast<void *>(0x00649100);
    AIObjectIdentity::ScalarDestroy005F6250();
}

} // namespace aoe2::pc
