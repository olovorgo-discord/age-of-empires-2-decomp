// Readable 1.0c image target range
//   0x005F6160 through 0x005F624F
//
// 0x005F6160 is the embedded object's deleting destructor. It invokes the
// embedded scalar destructor, tests bit zero of its one stack argument, and
// calls the free-memory helper only when that bit is set. The unresolved
// free helper is 0x006137BE. It returns the
// embedded object with RET 4.
//
// 0x005F6180 restores the embedded vtable at 0x00648EE0 and returns with RET.
// 0x005F6190 mirrors 0x005F6160 for the outer object. 0x005F6250 restores the
// outer vtable at 0x00648EE4, closes the shared AI history stream at
// 0x00792A3C through 0x00613896 when both
// +0x9C and the stream are non-null, clears +0xA0, and invokes the embedded
// scalar destructor at outer +0x04.
//
// Exact symbol grouping:
//   0x005F617B RET 4
//   0x005F617E through 0x005F617F two NOP bytes
//   0x005F6186 plain RET
//   0x005F6187 through 0x005F618F nine NOP bytes
//   0x005F61AB RET 4
//   0x005F61AE through 0x005F61AF two NOP bytes
//   0x005F6292 plain RET
//   0x005F6243 through 0x005F624F thirteen NOP bytes
//
// Deletion-flag bits above bit zero are ignored.
// The object and lifecycle names remain observational. This image has no
// usable RTTI or exported C++ type names.
// Byte-equivalence verification is still pending.

#include "ai_object_identity.h"

namespace aoe2::pc {

AIObjectEmbedded *AIObjectEmbedded::DeletingDestroy005F6160(std::uint32_t deletingFlags) {
    ScalarDestroy005F6180();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

void AIObjectEmbedded::ScalarDestroy005F6180() {
    vtablePointer = reinterpret_cast<void *>(0x00648EE0);
}

AIObjectIdentity *AIObjectIdentity::DeletingDestroy005F6190(std::uint32_t deletingFlags) {
    ScalarDestroy005F6250();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

void AIObjectIdentity::ScalarDestroy005F6250() {
    vtablePointer = reinterpret_cast<void *>(0x00648EE4);

    if (historyLoggingEnabled != 0 && CommonAIHistoryStream_00792A3C != nullptr) {
        CloseAIHistoryStream_00613896(CommonAIHistoryStream_00792A3C);
        CommonAIHistoryStream_00792A3C = nullptr;
    }

    fieldA0 = 0;
    baseObject.ScalarDestroy005F6180();
}

} // namespace aoe2::pc
