// Readable 1.0c image target ranges
//   0x005F62A0 through 0x005F62A3
//   0x005F62B0 through 0x005F62FC
//   0x005F6300 through 0x005F6306
//
// Twelve NOP bytes at 0x005F62A4 through 0x005F62AF follow the owner getter.
// Two NOP bytes at 0x005F62FD through 0x005F62FF follow the owner setter.
// Nine NOP bytes at 0x005F6307 through 0x005F630F follow the +0x98 getter.
//
// 0x005F62A0 is a 32-bit thiscall getter for the identifier at +0x4C.
// 0x005F62B0 is a 32-bit thiscall method with two stack arguments. It stores
// the first argument at +0x4C. A non-null second argument is copied into the
// +0x50 name buffer with the 0x3F-byte bound at 0x00614D60. A null
// argument copies the retail "Unknown" string at 0x00674424. Neither path
// modifies +0x98 or +0x9C. 0x005F6300 is a 32-bit thiscall getter for
// the positional field at +0x98.
//
// The owning AI object is still provisional because this image has no usable
// RTTI or exported C++ type names. Byte-equivalence verification is still pending.

#include "ai_object_identity.h"

#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

namespace {

constexpr std::size_t kOwnerNameCopyLength = 0x3F;
constexpr char kDefaultOwnerName[] = "Unknown";

} // namespace

std::uint32_t AIObjectIdentity::GetOwnerId005F62A0() const {
    return ownerId;
}

void AIObjectIdentity::SetOwnerIdAndName005F62B0(std::uint32_t identifier, const char *name) {
    ownerId = identifier;

    if (name == nullptr) {
        const std::size_t defaultLength = sizeof(kDefaultOwnerName);
        for (std::size_t index = 0; index < defaultLength; ++index) {
            ownerName[index] = kDefaultOwnerName[index];
        }
        return;
    }

    std::size_t copiedLength = 0;
    while (copiedLength < kOwnerNameCopyLength && name[copiedLength] != '\0') {
        ownerName[copiedLength] = name[copiedLength];
        ++copiedLength;
    }

    while (copiedLength < kOwnerNameCopyLength) {
        ownerName[copiedLength] = '\0';
        ++copiedLength;
    }
}

std::uint32_t AIObjectIdentity::GetField98_005F6300() const {
    return field98;
}

} // namespace aoe2::pc
