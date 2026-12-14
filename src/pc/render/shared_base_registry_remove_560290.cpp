// Readable 1.0c image target range 0x00560290 through 0x005602D9.
//
// The inventory grouping is 0x00560290 through 0x005602E0. The RET 4 instruction starts at 0x005602D7. Six NOP bytes at
// 0x005602DA through 0x005602DF complete the grouping before 0x005602E0.
//
// This 32-bit x86 thiscall method receives a 16-bit-code-unit name pointer on
// the stack and returns EAX as a zero-or-one integer. A null name returns zero.
// A non-null name is looked up through 0x00560600. When no node matches, the
// method returns zero. For the first forward match it decrements the registry
// count at +0x18, repairs the circular neighbors around the node, releases the
// node through 0x006139B4, and returns one. The removed node's own +0x04 and
// +0x08 links are not rewritten.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void ReleaseMemory_006139B4(void *pointer);

std::int32_t SharedBaseRegistry::RemoveNodeByName(const char16_t *name) {
    if (name == nullptr) {
        return 0;
    }

    SharedBaseRegistryNode *node = FindNodeByName(name);
    if (node == nullptr) {
        return 0;
    }

    --nodeCount018;
    node->previous->next = node->next;
    node->next->previous = node->previous;
    ReleaseMemory_006139B4(node);
    return 1;
}

} // namespace aoe2::pc