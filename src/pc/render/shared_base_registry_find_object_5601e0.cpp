// Readable 1.0c image target range 0x005601E0 through 0x005601F5.
//
// Eight NOP bytes at 0x005601F8 through 0x005601FF complete the
// grouping through 0x00560200.
//
// This 32-bit const thiscall method forwards its name argument to the node
// search at 0x00560600 and returns the shared-base object from the matching
// node. A null node produces a null object result.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

SharedBaseObject *SharedBaseRegistry::FindObjectByName(const char16_t *name) const {
    SharedBaseRegistryNode *node = FindNodeByName(name);

    if (node == nullptr) {
        return nullptr;
    }
    return node->object;
}

} // namespace aoe2::pc
