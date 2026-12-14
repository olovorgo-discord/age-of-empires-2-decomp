// Readable 1.0c image target range 0x00560570 through 0x0056059A.
//
// The inventory grouping is 0x00560570 through 0x005605A0. The RET 4
// instruction starts at 0x00560598 and spans three bytes. Five NOP bytes at
// 0x0056059B through 0x0056059F complete the grouping.
//
// This 32-bit x86 const thiscall method receives a SharedBaseObject pointer on
// the stack and returns EAX as a zero-or-one integer. A null object returns
// zero. A non-null object supplies its 16-bit name through 0x00438F30, and the
// predicate returns one when 0x00560600 finds a matching registry node. The
// comparison is by name, not by object pointer. No registry field is modified.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

std::int32_t SharedBaseRegistry::ContainsObject(const SharedBaseObject *object) const {
    if (object == nullptr) {
        return 0;
    }

    const char16_t *name = object->GetSharedBaseName();
    if (FindNodeByName(name) != nullptr) {
        return 1;
    }
    return 0;
}

} // namespace aoe2::pc
