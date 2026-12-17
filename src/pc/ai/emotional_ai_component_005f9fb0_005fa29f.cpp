// Readable 1.0c image target range
//   0x005F9FB0 through 0x005FA29F
//
// Six NOP bytes occupy 0x005FA0EA through 0x005FA0EF. Two NOP bytes occupy
// 0x005FA10E through 0x005FA10F. One NOP byte occupies 0x005FA27F. Eleven NOP
// bytes occupy 0x005FA295 through 0x005FA29F.
//
// 0x005F9FB0 is the first Emotional AI component constructor. It is a 32-bit x86
// thiscall method with two four-byte stack arguments. Its RET 8 is at
// 0x005FA0E7. It passes its first argument as the identity owner ID and its
// second argument as identity constructor 0x005F61B0's unread fourth argument.
// It clears +0xF0, installs vtable 0x00649344, writes 0x31 to the six dwords at
// +0xF4 through +0x108, and copies six retail stance strings and their
// terminators into the six 30-byte regions beginning at +0x10C.
//
// 0x005FA0F0 is the deleting destructor. Its RET 4 is at 0x005FA10B. It invokes
// 0x005FA280, honors only bit zero of its flags argument, optionally calls
// 0x006137BE, returns this, and cleans four stack bytes.
//
// 0x005FA110 is the alternate Emotional AI component constructor. It is a 32-bit
// x86 thiscall method with two four-byte stack arguments. Its RET 8 is at
// 0x005FA27C. It passes its first argument as the identity owner ID and zero as
// the identity constructor's unread fourth argument. It clears +0xF0, installs
// vtable 0x00649344, calls guarded-read helper 0x00542850 six times with its
// unchanged second argument as the stream descriptor, successive +0xF4-series
// destinations, and byte count four, then copies the same six retail stance
// strings.
//
// 0x005FA280 is the scalar destructor. It installs vtable 0x00649344, clears
// +0xF0, and jumps to identity scalar destructor 0x005F6250. Its JMP is at
// 0x005FA290. Through that destructor it closes the shared history stream
// according to +0x9C, clears
// +0xA0, and destroys the embedded identity object at +0x04. It preserves the
// six +0xF4-series dwords and the +0x10C stance regions.
//
// The direct first-constructor call is 0x0048A2DA. The direct alternate-
// constructor call is 0x0048A68A. The scalar destructor has direct calls at
// 0x005FA0F3 and 0x0048AA01. The vtable entry at 0x00649344 + 0x3C points to
// 0x005FA2A0, which is outside this grouping and is not reconstructed here.
//
// The class and positional argument names remain observational. This image has
// no usable RTTI or exported C++ symbols. Any larger retail Emotional AI-derived
// fields are not modeled and may begin at or after +0x1C0.
// Byte-equivalence verification is still pending.

#include "emotional_ai.h"

#include <cstring>

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kEmotionalAIModuleTypeId = 0x3EC;
constexpr std::uint32_t kEmotionalAIDefaultFieldF4 = 0x31;
constexpr char kEmotionalAIName[] = "Emotional AI";
constexpr const char *kEmotionalAIStanceNames[6] = {
    "Aggressive", "Compassionate", "Defensive", "Friendly", "Passive", "Vengeful",
};

void CopyCString(char *destination, const char *source) {
    std::memcpy(destination, source, std::strlen(source) + 1);
}

} // namespace

EmotionalAIComponent *EmotionalAIComponent::Construct005F9FB0(std::uint32_t ownerId, std::uint32_t argument008) {
    AIObjectIdentity::Construct005F61B0(kEmotionalAIName, kEmotionalAIModuleTypeId, ownerId, argument008);

    fieldF0 = nullptr;
    vtablePointer = reinterpret_cast<void *>(0x00649344);
    for (std::uint32_t &field : fieldF4) {
        field = kEmotionalAIDefaultFieldF4;
    }
    for (std::size_t index = 0; index < 6; ++index) {
        CopyCString(field10C[index], kEmotionalAIStanceNames[index]);
    }
    return this;
}

EmotionalAIComponent *EmotionalAIComponent::DeletingDestroy005FA0F0(std::uint32_t deletingFlags) {
    ScalarDestroy005FA280();

    if ((deletingFlags & 1U) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

EmotionalAIComponent *EmotionalAIComponent::Construct005FA110(std::uint32_t ownerId, std::uint32_t fieldF4StreamDescriptor) {
    AIObjectIdentity::Construct005F61B0(kEmotionalAIName, kEmotionalAIModuleTypeId, ownerId, 0);

    fieldF0 = nullptr;
    vtablePointer = reinterpret_cast<void *>(0x00649344);
    for (std::uint32_t &field : fieldF4) {
        ReadGuardedBytes_00542850(fieldF4StreamDescriptor, &field, sizeof(field));
    }
    for (std::size_t index = 0; index < 6; ++index) {
        CopyCString(field10C[index], kEmotionalAIStanceNames[index]);
    }
    return this;
}

void EmotionalAIComponent::ScalarDestroy005FA280() {
    vtablePointer = reinterpret_cast<void *>(0x00649344);
    fieldF0 = nullptr;
    AIObjectIdentity::ScalarDestroy005F6250();
}

} // namespace aoe2::pc
