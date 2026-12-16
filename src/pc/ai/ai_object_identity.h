#ifndef AOE2_PC_AI_OBJECT_IDENTITY_H
#define AOE2_PC_AI_OBJECT_IDENTITY_H

#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

// Provisional identity-bearing AI object recovered from 0x005F62A0,
// 0x005F62B0, and 0x005F6300. The object has no usable RTTI name in the
// retail image. Its +0x04 base subobject, +0x4C owner identifier, +0x50 owner
// name, +0x98 positional field, and +0x9C history-log flag are established by
// the constructors, destructors, and repeated calls from 0x0048A130 and
// 0x0048A5F0. Two large callers apply one identifier/name pair to every
// embedded AI manager.
struct AIObjectIdentity {
    void *vtablePointer;
    std::uint8_t baseObject004[0x4C - 0x04];

    std::uint32_t ownerId;
    char ownerName[0x98 - 0x50];
    std::uint32_t field98;
    std::uint32_t historyLoggingEnabled;

    std::uint32_t GetOwnerId005F62A0() const;
    void SetOwnerIdAndName005F62B0(std::uint32_t identifier, const char *name);
    std::uint32_t GetField98_005F6300() const;
};

static_assert(offsetof(AIObjectIdentity, ownerId) == 0x4C);
static_assert(offsetof(AIObjectIdentity, ownerName) == 0x50);
static_assert(offsetof(AIObjectIdentity, field98) == 0x98);
static_assert(offsetof(AIObjectIdentity, historyLoggingEnabled) == 0x9C);
static_assert(sizeof(AIObjectIdentity) >= 0xA0);

} // namespace aoe2::pc

#endif
