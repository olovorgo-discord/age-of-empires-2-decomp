// Readable 1.0c image target range 0x00560510 through 0x00560569.
//
// Four NOP bytes at 0x0056056C through 0x0056056F complete the grouping
// through 0x00560570.
//
// This 32-bit thiscall method deletes a shared-base object by name.
// The name lookup is the reconstructed node search at 0x00560600. A null or
// missing name returns zero without changing the registry. On a hit it
// decrements the count at +0x18, unlinks the node, conditionally invokes
// vtable slot zero on the referenced object with flags value one, releases
// the node through 0x006139B4, and returns one.
//
// The raw vtable entry is represented as a pointer to the SharedBaseObject
// member function that occupies slot zero. The reconstruction preserves the
// original member calling convention without extending the reconstructed
// object layout.
//
// Byte-equivalence verification is still pending.

#include "render.h"

#include <cstring>

extern "C" void ReleaseMemory_006139B4(void *pointer);

namespace aoe2::pc {

namespace {

using DeletingDestroyCallback =
    void (SharedBaseObject::*)(std::uint32_t) const;

static_assert(sizeof(DeletingDestroyCallback) >= sizeof(void *));

} // namespace

std::int32_t SharedBaseRegistry::DeleteObjectByName(const char16_t *name) {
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

    if (node->object != nullptr) {
        void *const *vtable = static_cast<void *const *>(node->object->vtablePointer);
        void *vtableEntry = vtable[0];

        alignas(DeletingDestroyCallback) unsigned char callbackStorage[
            sizeof(DeletingDestroyCallback)
        ] = {};
        std::memcpy(callbackStorage, &vtableEntry, sizeof(vtableEntry));

        DeletingDestroyCallback deletingDestroy;
        std::memcpy(&deletingDestroy, callbackStorage, sizeof(deletingDestroy));
        (node->object->*deletingDestroy)(1);
    }

    ReleaseMemory_006139B4(node);
    return 1;
}

} // namespace aoe2::pc
