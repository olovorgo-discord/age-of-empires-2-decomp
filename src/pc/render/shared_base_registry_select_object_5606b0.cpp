// Readable 1.0c image target ranges:
//   0x005606B0 through 0x0056070A
//   0x00560490 through 0x005604BB
//
// Three NOP bytes at 0x0056070D through 0x0056070F complete the first
// grouping through 0x00560710. Four NOP bytes at 0x005604BC through
// 0x005604BF complete the second grouping through 0x005604C0.
//
// 0x005606B0 is a 32-bit thiscall object-selection method. It takes the new
// object and a raw transition value as stack arguments, stores the old object
// at new object +0x04, deactivates the old object through vtable slot +0xD0
// with state zero, installs the new object at registry +0x10, activates the
// new object with state one, notifies it through vtable slot +0x20 with
// argument two, calls USER32!UpdateWindow through the import at 0x006352B4,
// using the window handle at 0x007911D8,
// and refreshes the secondary selection when the transition value is
// non-null. It returns with RET 8.
//
// 0x00560490 takes no stack argument. When the prior object at +0x0C is null
// it copies the selected object from +0x10 to +0x0C. When the two objects
// differ it stores the prior object at selected object +0x08, reproducing the
// direct write performed by the helper at 0x004392D0. The selected object is
// then copied to +0x0C.
//
// Byte-equivalence verification is still pending.

#include "render.h"

#include <cstddef>
#include <cstring>

extern "C" void *WindowHandle_007911D8;
extern "C" std::int32_t PC_WINAPI Import_UpdateWindow_006352B4(void *window);

namespace aoe2::pc {

namespace {

using SharedBaseCallback = void (SharedBaseObject::*)(std::uint32_t) const;

static_assert(sizeof(SharedBaseCallback) >= sizeof(void *));

void InvokeSharedBaseCallback(
    SharedBaseObject *object,
    std::size_t slotOffset,
    std::uint32_t argument) {
    void *const *vtable = static_cast<void *const *>(object->vtablePointer);
    void *vtableEntry = vtable[slotOffset / sizeof(void *)];

    alignas(SharedBaseCallback) unsigned char callbackStorage[
        sizeof(SharedBaseCallback)
    ] = {};
    std::memcpy(callbackStorage, &vtableEntry, sizeof(vtableEntry));

    SharedBaseCallback callback;
    std::memcpy(&callback, callbackStorage, sizeof(callback));
    (object->*callback)(argument);
}

} // namespace

void SharedBaseRegistry::SelectObject(
    SharedBaseObject *object,
    void *postSelection) {
    SharedBaseObject *oldObject = reference010;

    object->field004 = oldObject;

    if (oldObject != nullptr) {
        InvokeSharedBaseCallback(oldObject, 0xD0, 0);
    }

    reference010 = object;
    InvokeSharedBaseCallback(object, 0xD0, 1);
    InvokeSharedBaseCallback(object, 0x20, 2);
    static_cast<void>(Import_UpdateWindow_006352B4(WindowHandle_007911D8));

    if (postSelection != nullptr) {
        RefreshObjectSelection();
    }
}

void SharedBaseRegistry::RefreshObjectSelection() {
    SharedBaseObject *priorObject = reference00C;
    SharedBaseObject *selectedObject = reference010;

    if (priorObject != nullptr && priorObject != selectedObject) {
        selectedObject->field008 = priorObject;
    }

    reference00C = selectedObject;
}

} // namespace aoe2::pc
