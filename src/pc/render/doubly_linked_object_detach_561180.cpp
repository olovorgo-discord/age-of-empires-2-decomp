// Readable 1.0c image target range 0x00561180 through 0x005611D8.
//
// The inventory grouping is 0x00561180 through 0x005611E0. The RET 4
// instruction starts at 0x005611D6 and spans three bytes. Seven NOP bytes at
// 0x005611D9 through 0x005611DF complete the grouping.
//
// This 32-bit x86 thiscall method detaches one node from a nullable-terminator
// doubly linked list. It advances the owner head at +0x58 when the node is the
// first node, retreats the owner tail at +0x5C when the node is the last node,
// and repairs each non-null neighbor. It then clears the detached node's +0x04
// and +0x08 links while preserving its object pointer at +0x00. The owner
// object reference at +0x3C is cleared only when it equals the detached node's
// object pointer.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

void DoublyLinkedObjectList::Method020(std::uint32_t argument) {
    static_cast<void>(argument);
}

void DoublyLinkedObjectList::DetachNode(DoublyLinkedObjectNode *node) {
    if (first058 == node) {
        first058 = node->next;
    }
    if (last05C == node) {
        last05C = node->previous;
    }

    if (node->previous != nullptr) {
        node->previous->next = node->next;
    }
    if (node->next != nullptr) {
        node->next->previous = node->previous;
    }

    void *nodeObject = node->object;
    node->previous = nullptr;
    node->next = nullptr;

    if (objectReference03C == nodeObject) {
        objectReference03C = nullptr;
    }
}

} // namespace aoe2::pc
