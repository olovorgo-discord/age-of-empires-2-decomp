// Readable 1.0c image target ranges:
//   0x005F6100 through 0x005F615F
//   0x005F61B0 through 0x005F6240
//
// Four NOP bytes occupy 0x005F615C through 0x005F615F. Thirteen NOP bytes
// occupy 0x005F6243 through 0x005F624F. The intervening lifecycle group is
// reconstructed by ai_object_lifecycle_5f6160_5f6250.cpp.
//
// 0x005F6100 is the embedded object's 32-bit thiscall constructor with two
// stack arguments. It stores the second argument, an observed module-type
// identifier, at embedded +0x04. A non-null first argument is copied through
// 0x00614D60 with count 0x3F into embedded +0x08. A null argument copies only
// the terminating byte of the retail empty string at 0x00683CE8. It returns the
// embedded
// object with RET 8.
//
// 0x005F61B0 is the outer object's 32-bit thiscall constructor with four stack
// arguments. The first is the copied module name, the second is the module-type
// identifier, and the third is stored at +0x4C. The fourth stack argument at
// +0x10 is not read, but RET 0x10 proves that callers must supply it.
//
// The outer constructor initializes +0x90, +0x94, +0x98, +0x9C, and +0xA0 to
// zero, sets +0xE4 to 5, +0xE8 to 0x32, and +0xEC to zero, installs the outer
// vtable, copies the retail "Unknown" string at 0x00674424 into +0x50, and
// clears the separate byte at +0xA4. Seventeen direct callers pair names with
// module identifiers from 0x3E8 ("Main Decision AI") through 0x3F2 ("Trade AI").
//
// The object and constructor names remain observational. This image has no
// usable RTTI or exported C++ type names.
// Byte-equivalence verification is still pending.

#include "ai_object_identity.h"

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kNameCopyLength = 0x3F;
constexpr std::uint32_t kField90 = 0;
constexpr std::uint32_t kField94 = 0;
constexpr std::uint32_t kField98 = 0;
constexpr std::uint32_t kHistoryDisabled = 0;
constexpr std::uint32_t kFieldA0 = 0;
constexpr std::uint32_t kFieldE4 = 5;
constexpr std::uint32_t kFieldE8 = 0x32;
constexpr std::uint32_t kFieldEC = 0;
constexpr char kDefaultOwnerName[] = "Unknown";

} // namespace

AIObjectEmbedded *AIObjectEmbedded::Construct005F6100(const char *name, std::uint32_t moduleTypeId) {
    this->moduleTypeId = moduleTypeId;
    vtablePointer = reinterpret_cast<void *>(0x00648EE0);

    if (name == nullptr) {
        this->name[0] = '\0';
    } else {
        CopyBoundedText_00614D60(this->name, name, kNameCopyLength);
    }

    return this;
}

AIObjectIdentity *AIObjectIdentity::Construct005F61B0(const char *name, std::uint32_t moduleTypeId, std::uint32_t ownerId,
                                                      std::uint32_t unusedArgument010) {
    baseObject.Construct005F6100(name, moduleTypeId);
    this->ownerId = ownerId;

    field90 = kField90;
    field94 = kField94;
    field98 = kField98;
    historyLoggingEnabled = kHistoryDisabled;
    fieldA0 = kFieldA0;
    fieldE4 = kFieldE4;
    fieldE8 = kFieldE8;
    fieldEC = kFieldEC;
    vtablePointer = reinterpret_cast<void *>(0x00648EE4);

    for (std::size_t index = 0; index < sizeof(kDefaultOwnerName); ++index) {
        ownerName[index] = kDefaultOwnerName[index];
    }

    fieldA4 = 0;
    return this;
}

} // namespace aoe2::pc
