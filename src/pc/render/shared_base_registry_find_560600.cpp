// Readable 1.0c image target range 0x00560600 through 0x005606A3.
//
// The inventory grouping is 0x00560600 through 0x005606B0. A separate
// 9-byte callable method occupies 0x005606A4 through 0x005606AC, and three NOP bytes at 0x005606AD
// through 0x005606AF complete the grouping.
//
// This 32-bit const thiscall method receives one 16-bit-code-unit name pointer
// on the stack. A null name returns a null node before walking the list. A
// non-null name walks forward from the node after the sentinel at +0x14. It
// obtains each candidate name through the getter at 0x00438F30 and compares
// 16-bit code units until they differ or a terminating zero code unit is seen.
// The original performs a second equality check on the selected node before it
// returns, and this reconstruction preserves that two-phase shape.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

namespace {

int CompareSharedBaseNames(const char16_t *left, const char16_t *right) {
    while (true) {
        const char16_t leftCodeUnit = *left++;
        const char16_t rightCodeUnit = *right++;

        if (leftCodeUnit != rightCodeUnit) {
            return leftCodeUnit < rightCodeUnit ? -1 : 1;
        }
        if (leftCodeUnit == 0) {
            return 0;
        }
    }
}

} // namespace

SharedBaseRegistryNode *SharedBaseRegistry::FindNodeByName(const char16_t *name) const {
    if (name == nullptr) {
        return nullptr;
    }

    SharedBaseRegistryNode *node = sentinel014->next;
    while (node != sentinel014) {
        if (CompareSharedBaseNames(node->object->GetSharedBaseName(), name) == 0) {
            break;
        }
        node = node->next;
    }

    if (node == sentinel014) {
        return nullptr;
    }
    if (CompareSharedBaseNames(node->object->GetSharedBaseName(), name) == 0) {
        return node;
    }
    return nullptr;
}

} // namespace aoe2::pc
