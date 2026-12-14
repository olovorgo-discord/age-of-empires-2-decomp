// Readable 1.0c image target range 0x00560320 through 0x00560364.
//
// Two NOP bytes at 0x0056036E and 0x0056036F complete the grouping through
// 0x00560370.
//
// This 32-bit thiscall method looks up a shared-base node by its 16-bit name.
// The lookup is the reconstructed node search at 0x00560600.
// A missing name returns zero without changing any field. On a hit it invokes
// captured-input cleanup on the object reference at +0x04, clears +0x0C and
// then +0x08, forwards the found node object and the second argument to the
// object-selection method at 0x005606B0, and returns one. The node count and
// sentinel are retained.
//
// 0x005606B0 is reconstructed as SelectObject. Its two vtable calls, the
// USER32 UpdateWindow import, and the trailing selector-refresh branch at
// 0x00560490 are handled by that method.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

std::int32_t SharedBaseRegistry::SelectObjectByName(
    const char16_t *name,
    void *postSelection) {
    SharedBaseRegistryNode *node = FindNodeByName(name);

    if (node == nullptr) {
        return 0;
    }

    if (reference004 != nullptr) {
        reference004->ReleaseCapturedInput();
    }

    reference00C = nullptr;
    reference008 = nullptr;

    SelectObject(node->object, postSelection);
    return 1;
}

} // namespace aoe2::pc
