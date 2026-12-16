// Behavior test for the PC AI identity methods
//   0x005F62A0 owner identifier getter
//   0x005F62B0 owner identifier and name setter
//   0x005F6300 positional-field getter

#include "ai_object_identity.h"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <string_view>

namespace {

constexpr int kMismatch = 2;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void CheckPrefix(const char *actual, std::string_view expected, std::size_t span, const char *what) {
    const bool prefixMatches = std::equal(expected.begin(), expected.end(), actual, actual + expected.size()) &&
                               std::all_of(actual + expected.size(), actual + span, [](char value) { return value == '\0'; });
    Check(prefixMatches, what);
}

void CheckUncopiedNameTail(const char *ownerName, std::size_t copiedLength, const char *what) {
    const bool tailMatches = std::all_of(ownerName + copiedLength, ownerName + (0x98 - 0x50), [](char value) { return value == '#'; });
    Check(tailMatches, what);
}

void VerifyLayoutContracts() {
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, ownerId) == 0x4C);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, ownerName) == 0x50);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, field98) == 0x98);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, historyLoggingEnabled) == 0x9C);
    static_assert(sizeof(aoe2::pc::AIObjectIdentity) >= 0xA0);
}

} // namespace

int main() {
    VerifyLayoutContracts();

    aoe2::pc::AIObjectIdentity object{};
    std::fill(reinterpret_cast<char *>(&object), reinterpret_cast<char *>(&object) + sizeof(object), '#');

    object.ownerId = 0x12345678;
    object.field98 = 0xABCD1234;
    object.historyLoggingEnabled = 0x0BADF00D;
    Check(object.GetOwnerId005F62A0() == 0x12345678, "0x005F62A0 returns the owner identifier at +0x4C");
    Check(object.GetField98_005F6300() == 0xABCD1234, "0x005F6300 returns the positional field at +0x98");

    constexpr std::size_t kCopiedNameBytes = 0x3F;
    object.SetOwnerIdAndName005F62B0(7, "Alice");
    Check(object.ownerId == 7, "0x005F62B0 replaces the owner identifier");
    CheckPrefix(object.ownerName, "Alice", kCopiedNameBytes, "0x005F62B0 copies and zero-pads the first 0x3F name bytes");
    CheckUncopiedNameTail(object.ownerName, kCopiedNameBytes, "0x005F62B0 leaves the complete uncopied name tail unchanged");
    Check(object.ownerName[kCopiedNameBytes] == '#', "0x005F62B0 leaves name bytes from +0x3F through +0x4B untouched");
    Check(object.field98 == 0xABCD1234, "0x005F62B0 leaves the fields at +0x98 and +0x9C unchanged");
    Check(object.historyLoggingEnabled == 0x0BADF00D, "0x005F62B0 leaves +0x9C unchanged");

    char longName[81];
    std::fill(std::begin(longName), std::end(longName), 'N');
    longName[80] = '\0';
    object.SetOwnerIdAndName005F62B0(9, longName);
    Check(std::all_of(object.ownerName, object.ownerName + kCopiedNameBytes, [](char value) { return value == 'N'; }),
          "0x005F62B0 truncates a long name at 0x3F bytes");
    CheckUncopiedNameTail(object.ownerName, kCopiedNameBytes, "0x005F62B0 leaves the complete tail unchanged after truncation");
    Check(object.ownerName[kCopiedNameBytes] == '#', "0x005F62B0 does not overwrite the uncopied name-tail bytes");

    object.SetOwnerIdAndName005F62B0(11, nullptr);
    Check(object.ownerId == 11, "0x005F62B0 stores the null-name identifier");
    CheckPrefix(object.ownerName, "Unknown", sizeof("Unknown"), "0x005F62B0 substitutes the retail Unknown string for a null name");
    CheckUncopiedNameTail(object.ownerName, kCopiedNameBytes, "0x005F62B0 leaves the complete tail unchanged on the null path");
    Check(object.ownerName[sizeof("Unknown")] == 'N', "0x005F62B0 copies only Unknown and its terminator on the null path");

    return 0;
}
