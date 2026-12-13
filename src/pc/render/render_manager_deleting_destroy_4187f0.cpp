// Readable 1.0c image target range starts at 0x004187F0 and ends with the
// ret instruction at 0x0041880B. That three-byte ret spans through
// 0x0041880D. The inventory grouping continues through 0x00418810, and its
// two trailing NOP bytes at 0x0041880E and 0x0041880F are not part of this callable method.
//
// This 32-bit thiscall deleting destructor takes one stack argument, removes
// four argument bytes on return, and returns the original object pointer. It
// always calls the scalar destructor at 0x00418810. When bit zero of the flags
// argument is set it also releases the object storage through 0x006137BE.
//
// Byte-equivalence verification is still pending.

#include "render.h"

namespace aoe2::pc {

extern "C" void FreeMemory_006137BE(void *pointer);

RenderManager *RenderManager::DeletingDestroy(std::uint32_t flags) {
    Destroy();

    if ((flags & 1u) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

} // namespace aoe2::pc
