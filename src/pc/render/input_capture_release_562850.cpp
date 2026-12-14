// Readable 1.0c image target range 0x00562850 through 0x00562882.
//
// The inventory grouping is 0x00562850 through 0x00562890. Thirteen NOP bytes
// at 0x00562883 through 0x0056288F follow the callable code.
//
// This 32-bit non-const thiscall method takes no stack argument and returns
// no value. It returns immediately when the receiver's captured-input field at
// +0x68 is null. For a non-null field it reads the fixed input-capture manager
// object at 0x007861B8. It reads that target through 0x00553EA0. When the
// active target at +0x04 equals the receiver, it stores null through
// 0x004370B0 and invokes the USER32.ReleaseCapture import slot at 0x0063539C.
// In every non-null case it finally clears the receiver's field at +0x68.
//
// Byte-equivalence verification is still pending.

#include "../memory/win32_abi.h"
#include "render.h"

namespace aoe2::pc {

extern "C" InputCaptureManager InputCaptureManager_007861B8;

extern "C" std::int32_t PC_WINAPI Import_ReleaseCapture_0063539C();

void InputCaptureTarget::ReleaseCapturedInput() {
    if (capturedInput068 == nullptr) {
        return;
    }

    if (InputCaptureManager_007861B8.GetActiveTarget() == this) {
        InputCaptureManager_007861B8.SetActiveTarget(nullptr);
        static_cast<void>(Import_ReleaseCapture_0063539C());
    }

    capturedInput068 = nullptr;
}

} // namespace aoe2::pc
