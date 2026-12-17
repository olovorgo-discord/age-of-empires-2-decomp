// Readable 1.0c image target range
//   0x005FB450 through 0x005FB92F
//
// The range contains one 32-bit x86 thiscall method. Its RET 4 is at
// 0x005FB926. Paired vtable slots reference this method and place the next
// method at 0x005FB930. Its sole stack argument is
// retained in EBX and passed as the first argument to transfer helper
// 0x00542AA0. The method performs no object mutation and always returns one.
//
// The fixed component transfer order is:
//
// 1.  The signed first-list count at +0xF0.
// 2.  The length of the component text at +0x1F8.
// 3.  The component text bytes, excluding the terminator.
// 4.  The floats at +0x2FC, +0x300, and +0x304.
// 5.  The values at +0x308 and +0x30C.
//
// The first-list walk begins at the sentinel's oldest link at +0x160. It follows
// each item's +0x6C link and stops at either the sentinel or a null link. Each
// item contributes fifteen transfers:
//
// 1.  Item text length and text bytes.
// 2.  The three positional values at +0x04, +0x08, and +0x0C.
// 3.  The six floats at +0x50 through +0x64.
// 4.  The integer at +0x68.
// 5.  The three values at +0x74, +0x78, and +0x7C.
//
// After the first-list walk, the method transfers the signed second-list count
// at +0x174 and walks the second list from +0x1E4 in the same way. Neither
// count controls its corresponding loop. The raw count is transferred first,
// while traversal is controlled exclusively by the linked-list pointers. A zero
// second-list count therefore does not suppress items that are still linked.
//
// Neither count controls its corresponding loop.
// The three positional item values use retail getters 0x00553EA0, 0x00439380, and
// 0x005812D0. The item text uses 0x005FD7C0. The six floats use 0x005FD7D0,
// 0x005FD7E0, 0x005FD7F0, 0x005FD800, 0x005FD810, and 0x005FD820, while +0x68
// uses 0x005FD830. The values at +0x74 and +0x78 use 0x005FD4D0 and
// 0x005629D0, and +0x7C uses 0x005FC2A0. Text is copied to a 0x104-byte stack
// buffer through strlen/strcpy semantics and the transfer length excludes the
// terminating byte. The retail code trusts both source texts to be
// NUL-terminated and does not add a new bound.
//
// The method and all positional field names remain observational. This image has
// no usable RTTI or exported C++ symbol for this family. Byte-equivalence
// verification is still pending.
// Byte-equivalence verification is still pending.

#include "conai.h"

#include <cstring>

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kSerializationTransferSize = 4;
constexpr std::size_t kTextBufferSize = 0x104;

ConAIObject *NextListItem(ConAIObject *item) {
    return static_cast<ConAIObject *>(item->field6C);
}

void TransferValue(std::uint32_t serializer, const void *value) {
    TransferSerializationData_00542AA0(serializer, value, kSerializationTransferSize);
}

void TransferReturnedValue(std::uint32_t serializer, std::uint32_t value) {
    TransferSerializationData_00542AA0(serializer, &value, kSerializationTransferSize);
}

void TransferReturnedFloat(std::uint32_t serializer, float value) {
    TransferSerializationData_00542AA0(serializer, &value, kSerializationTransferSize);
}

void TransferText(std::uint32_t serializer, const char *text) {
    char buffer[kTextBufferSize];
    std::strcpy(buffer, text);

    const std::uint32_t length = static_cast<std::uint32_t>(std::strlen(buffer));
    TransferSerializationData_00542AA0(serializer, &length, kSerializationTransferSize);
    TransferSerializationData_00542AA0(serializer, buffer, length);
}

void TransferListItem(std::uint32_t serializer, ConAIObject *item) {
    TransferText(serializer, item->GetText005FD7C0());

    TransferReturnedValue(serializer, CallConAIObjectGetter00553EA0(item));
    TransferReturnedValue(serializer, CallConAIObjectGetter00439380(item));
    TransferReturnedValue(serializer, CallConAIObjectGetter005812D0(item));

    TransferReturnedFloat(serializer, item->GetField50_005FD7D0());
    TransferReturnedFloat(serializer, item->GetField54_005FD7E0());
    TransferReturnedFloat(serializer, item->GetField58_005FD7F0());
    TransferReturnedFloat(serializer, item->GetField5C_005FD800());
    TransferReturnedFloat(serializer, item->GetField60_005FD810());
    TransferReturnedFloat(serializer, item->GetField64_005FD820());
    TransferReturnedValue(serializer, item->GetField68_005FD830());

    TransferReturnedValue(serializer, CallConAIObjectGetter005FD4D0(item));
    TransferReturnedValue(serializer, CallConAIObjectGetter005629D0(item));
    TransferReturnedValue(serializer, item->GetField7C_005FC2A0());
}

} // namespace

std::uint32_t ConAIComponent::Serialize005FB450(std::uint32_t serializer) {
    TransferValue(serializer, &fieldF0);
    TransferText(serializer, field1F8);
    TransferValue(serializer, &field2FC);
    TransferValue(serializer, &field300);
    TransferValue(serializer, &field304);
    TransferValue(serializer, &field308);
    TransferValue(serializer, &field30C);

    for (ConAIObject *item = static_cast<ConAIObject *>(fieldF4.field6C); item != &fieldF4 && item != nullptr; item = NextListItem(item)) {
        TransferListItem(serializer, item);
    }

    TransferValue(serializer, &field174);

    for (ConAIObject *item = static_cast<ConAIObject *>(field178.field6C); item != &field178 && item != nullptr; item = NextListItem(item)) {
        TransferListItem(serializer, item);
    }

    return 1;
}

} // namespace aoe2::pc