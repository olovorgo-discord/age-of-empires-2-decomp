// Readable 1.0c image target range
//   0x005F5B90 through 0x005F5C3F
//
// Twelve NOP bytes occupy 0x005F5BC4 through 0x005F5BCF. Two NOP bytes occupy
// 0x005F5BEE through 0x005F5BEF. One NOP byte occupies 0x005F5C1F. Eleven NOP
// bytes occupy 0x005F5C35 through 0x005F5C3F.
//
// 0x005F5B90 is the first Trade AI component constructor. It is a 32-bit x86
// thiscall method with two four-byte stack arguments and returns with RET 8.
// It captures its first argument in EAX before saving ESI. It then loads its
// second argument into ECX and pushes both arguments. The call to 0x005F61B0
// therefore receives the retail "Trade AI" name, module type 0x3F2, this
// method's first argument as the base owner identifier, and this method's
// second argument as the base constructor's unread fourth argument. It clears
// +0xF0 and installs vtable 0x00648924.
//
// 0x005F5BF0 is the second Trade AI component constructor. It is also a
// 32-bit x86 thiscall method with two four-byte stack arguments and returns
// with RET 8. It captures only its first argument. It pushes constant zero and
// that captured first argument before pushing module type 0x3F2 and the retail
// "Trade AI" name. The base constructor therefore receives zero as its unread
// fourth argument. 0x005F5BF0 never reads its own second stack argument; it
// exists only in the two-argument calling convention. It likewise clears
// +0xF0 and installs vtable 0x00648924.
//
// 0x005F5BD0 is the deleting destructor. Its RET 4 occurs at 0x005F5BEB.
// It invokes 0x005F5C20, honors only bit zero of its flags argument,
// optionally calls 0x006137BE, returns this, and cleans four stack bytes.
//
// 0x005F5C20 is the scalar destructor. Its JMP 0x005F6250 occurs at
// 0x005F5C30. It installs vtable 0x00648924, clears +0xF0, and tail-jumps to
// the identity scalar destructor at 0x005F6250. Through that destructor it
// closes the shared history stream according to +0x9C, clears +0xA0, and
// destroys the embedded identity object at +0x04.
//
// The direct constructor callers are the enclosing constructors at
// 0x0048A344 and 0x0048A6E4. The larger retail derived layout beginning at
// +0xF4 remains pending. It is intentionally not represented by this
// component.
//
// The class name and positional arguments remain observational. This image has
// no usable RTTI or exported C++ symbols.
// Byte-equivalence verification is still pending.

#include "trade_ai.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kTradeAIModuleTypeId = 0x3F2;
constexpr char kTradeAIName[] = "Trade AI";

} // namespace

TradeAIComponent *TradeAIComponent::Construct005F5B90(std::uint32_t ownerId, std::uint32_t argument008) {
    AIObjectIdentity::Construct005F61B0(kTradeAIName, kTradeAIModuleTypeId, ownerId, argument008);
    fieldF0 = 0;
    vtablePointer = reinterpret_cast<void *>(0x00648924);
    return this;
}

TradeAIComponent *TradeAIComponent::Construct005F5BF0(std::uint32_t ownerId, std::uint32_t unusedArgument008) {
    AIObjectIdentity::Construct005F61B0(kTradeAIName, kTradeAIModuleTypeId, ownerId, 0);
    fieldF0 = 0;
    vtablePointer = reinterpret_cast<void *>(0x00648924);
    return this;
}

TradeAIComponent *TradeAIComponent::DeletingDestroy005F5BD0(std::uint32_t deletingFlags) {
    ScalarDestroy005F5C20();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

void TradeAIComponent::ScalarDestroy005F5C20() {
    vtablePointer = reinterpret_cast<void *>(0x00648924);
    fieldF0 = 0;
    AIObjectIdentity::ScalarDestroy005F6250();
}

} // namespace aoe2::pc
