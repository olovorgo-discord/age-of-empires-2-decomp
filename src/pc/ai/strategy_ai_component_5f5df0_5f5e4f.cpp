// Readable 1.0c image target range
//   0x005F5DF0 through 0x005F5E4F
//
// Six NOP bytes occupy 0x005F5E1A through 0x005F5E1F. Two NOP bytes occupy
// 0x005F5E3E through 0x005F5E3F. Five NOP bytes occupy 0x005F5E4B through
// 0x005F5E4F.
//
// 0x005F5DF0 is the Strategy AI component constructor. It is a 32-bit x86
// thiscall method with two four-byte stack arguments and returns with RET 8.
// It captures its first argument in EAX before saving ESI and later pushes it
// after loading its second argument into ECX. The call to 0x005F61B0 therefore
// receives the retail "Strategy AI" name, module type 0x3F0, this method's
// first argument as the base owner identifier, and this method's second
// argument as the base constructor's unread fourth argument. After the base
// call it installs vtable 0x00648BA0 at +0x00.
//
// 0x005F5E20 is the deleting destructor. Its RET 4 occurs at 0x005F5E3B.
// It invokes 0x005F5E40, honors only bit zero of its flags argument, optionally
// calls 0x006137BE, returns this, and cleans four stack bytes.
//
// 0x005F5E40 is the scalar destructor. Its JMP 0x005F6250 occurs at 0x005F5E46.
// It installs vtable 0x00648BA0 and tail-jumps to the identity scalar
// destructor at 0x005F6250. Through that destructor it closes the shared
// history stream according to +0x9C, clears +0xA0, and destroys the embedded
// identity object at +0x04.
//
// The direct callers are the enclosing constructors at 0x00488487 and
// 0x0048861A. The larger retail derived layout beginning at +0xF0 remains pending.
// It is intentionally not represented by this component.
//
// The class name and both positional arguments remain observational. This
// image has no usable RTTI or exported C++ symbols.
// Byte-equivalence verification is still pending.

#include "strategy_ai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kStrategyAIModuleTypeId = 0x3F0;
constexpr char kStrategyAIName[] = "Strategy AI";

} // namespace

StrategyAIComponent *StrategyAIComponent::Construct005F5DF0(std::uint32_t ownerId, std::uint32_t argument008) {
    AIObjectIdentity::Construct005F61B0(kStrategyAIName, kStrategyAIModuleTypeId, ownerId, argument008);
    vtablePointer = reinterpret_cast<void *>(0x00648BA0);
    return this;
}

StrategyAIComponent *StrategyAIComponent::DeletingDestroy005F5E20(std::uint32_t deletingFlags) {
    ScalarDestroy005F5E40();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

void StrategyAIComponent::ScalarDestroy005F5E40() {
    vtablePointer = reinterpret_cast<void *>(0x00648BA0);
    AIObjectIdentity::ScalarDestroy005F6250();
}

} // namespace aoe2::pc
