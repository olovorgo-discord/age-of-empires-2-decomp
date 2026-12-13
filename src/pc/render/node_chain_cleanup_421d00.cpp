// Readable 1.0c image target range 0x00421D00 through 0x00421D33.
//
// The inventory grouping that begins at 0x00421D00 continues through
// 0x00421D80. Twelve NOP bytes at 0x00421D34 through 0x00421D3F follow this
// method, and the unrelated following method begins at 0x00421D40.
//
// This 32-bit thiscall method reads the head pointer at RenderManager +0x374.
// If the head is null it writes null to the owning field and returns. For a
// non-null chain it reads each node's next pointer from +0x00 before releasing
// the node through 0x006139B4. It terminates when a node's next pointer is
// null and then writes null to RenderManager +0x374. Neither the individual
// next pointers nor a released node's contents are cleared before release.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void ReleaseMemory_006139B4(void *pointer);

void RenderManager::DrainAndClearNodeChain() {
    RenderManagerLinkedNode *node = nodeChain374;
    if (node == nullptr) {
        nodeChain374 = nullptr;
        return;
    }

    do {
        RenderManagerLinkedNode *nextNode = node->next;
        ReleaseMemory_006139B4(node);
        node = nextNode;
    } while (node != nullptr);

    nodeChain374 = nullptr;
}

} // namespace aoe2::pc
