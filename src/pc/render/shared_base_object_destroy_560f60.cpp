// Readable 1.0c image target range 0x00560F60 through 0x00561004.
//
// The inventory grouping is 0x00560F60 through 0x00561010. Eleven NOP bytes at
// 0x00561005 through 0x0056100F follow the callable code.
//
// This 32-bit non-const thiscall method installs the shared-base vtable
// 0x00642A90 and releases captured input through 0x00562850. It uses
// 0x00560570 to test registry membership and 0x00438F30 plus 0x00560290 to
// remove a matching node. It clears matching references through 0x005602E0 in
// the fixed registry at 0x007861B8. It detaches a linked node through
// 0x00561180 and releases that node through 0x006139B4. It conditionally
// deletes a GDI object through import 0x00635034, notifies the linked-object
// owner through virtual slot +0x20 when no node was detached, and finally
// releases the 16-bit name pointer without clearing it.
//
// Byte-equivalence verification is still pending.

#include "../memory/win32_abi.h"
#include "render.h"

namespace aoe2::pc {

extern "C" SharedBaseRegistry SharedBaseRegistry_007861B8;

extern "C" void ReleaseMemory_006139B4(void *pointer);
extern "C" std::int32_t PC_WINAPI Import_DeleteObject_00635034(void *object);

void SharedBaseObject::Destroy() {
    vtablePointer = reinterpret_cast<void *>(0x00642a90);
    ReleaseCapturedInput();

    if (sharedBaseName != nullptr) {
        if (SharedBaseRegistry_007861B8.ContainsObject(this) != 0) {
            const char16_t *name = GetSharedBaseName();
            SharedBaseRegistry_007861B8.RemoveNodeByName(name);
        }
    }

    SharedBaseRegistry_007861B8.ClearReferencesToObject(this);

    DoublyLinkedObjectNode *node = linkedObjectNode054;
    if (node != nullptr) {
        DoublyLinkedObjectList *list = linkedObjectList040;
        if (list != nullptr) {
            list->DetachNode(node);
            linkedObjectList040 = nullptr;
        }
        ReleaseMemory_006139B4(node);
        linkedObjectNode054 = nullptr;
    }

    void *gdiObject = gdiObject08C;
    field058 = nullptr;
    if (gdiObject != nullptr) {
        static_cast<void>(Import_DeleteObject_00635034(gdiObject));
        gdiObject08C = nullptr;
    }

    if (linkedObjectList040 != nullptr) {
        DoublyLinkedObjectOwner *owner = linkedObjectList040;
        owner->Method020(2);
    }

    if (sharedBaseName != nullptr) {
        ReleaseMemory_006139B4(const_cast<char16_t *>(sharedBaseName));
    }
}

} // namespace aoe2::pc