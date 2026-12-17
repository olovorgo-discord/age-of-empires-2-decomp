// Native behavior coverage for 0x005FC310 and 0x005FD350.

#include "build_ai.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <iostream>
#include <string>
#include <vector>

using aoe2::pc::AIObjectIdentity;
using aoe2::pc::BuildAIComponent;
using aoe2::pc::BuildAIListComponent;

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kFill = 0xA5;
constexpr std::uint32_t kOwnerId = 0x47;
constexpr std::uint32_t kIgnoredArgument008 = 0x51AA51AA;
constexpr std::uint32_t kNegativeOne = 0xFFFFFFFFu;
constexpr std::uint32_t kBuildAIModuleTypeId = 0x3E9;
void *kBuildAIObjectVtable = reinterpret_cast<void *>(0x006496A4);
void *kBuildAIListVtable = reinterpret_cast<void *>(0x00649780);
struct CopyCall {
    void *destination;
    std::string source;
    std::uint32_t count;
};

std::vector<CopyCall> copyCalls;

constexpr char kNoneText[] = "None";

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

template <typename TObject> void Seed(TObject &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kFill);
}

void CheckBaseObject(BuildAIListComponent &list, const char *what) {
    Check(list.vtablePointer == kBuildAIListVtable, what);
    Check(list.field04 == kNegativeOne && list.field08 == kNegativeOne && list.field0C == kNegativeOne,
          "0x005FD350 initializes the three identifier fields through the base constructor");
    Check(list.field10[0] == '\0', "0x005FD350 initializes only the base text terminator");
    Check(std::all_of(list.field10 + 1, list.field10 + 0x40, [](char value) { return static_cast<std::uint8_t>(value) == kFill; }),
          "0x005FD350 leaves the remainder of the base text buffer unchanged");
    Check(list.field50 == 0.0f && list.field54 == 0.0f && list.field58 == 0.0f && list.field5C == 0.0f && list.field60 == 0.0f &&
              list.field64 == 0.0f && list.field68 == 0,
          "0x005FD350 clears the six base float fields and +0x68");
    Check(list.field6C == nullptr && list.field70 == nullptr, "0x005FD350 clears both base link fields");
    Check(list.field74 == kNegativeOne, "0x005FD350 stores -1 at +0x74");
    Check(list.field78 == 0 && list.field7C == 0 && list.field80 == 0 && list.field84 == 0 && list.field88 == 0,
          "0x005FD350 clears +0x78 through +0x88");
    Check(list.field8C == kNegativeOne && list.field90 == kNegativeOne && list.field94 == kNegativeOne && list.field98 == kNegativeOne,
          "0x005FD350 stores -1 at +0x8C, +0x90, +0x94, and +0x98");
    Check(list.field9C == 0 && list.fieldA0 == 0 && list.fieldA8 == 0 && list.fieldAC == 0, "0x005FD350 clears +0x9C, +0xA0, +0xA8, and +0xAC");
    Check(list.fieldA4 == kNegativeOne, "0x005FD350 stores -1 at +0xA4");
}

} // namespace

extern "C" {

char *CopyBoundedText_00614D60(char *destination, const char *source, std::uint32_t count) {
    copyCalls.push_back({destination, source == nullptr ? "" : source, count});
    const char *cursor = source;
    for (std::uint32_t index = 0; index < count; ++index) {
        if (cursor == nullptr || *cursor == '\0') {
            destination[index] = '\0';
        } else {
            destination[index] = *cursor++;
        }
    }
    return destination;
}

void FreeMemory_006137BE(void *pointer) {
    (void)pointer;
}

} // extern "C"

int main() {
    static_assert(sizeof(BuildAIListComponent) == 0xB0);
    static_assert(sizeof(BuildAIComponent) == 0x5C0);

    BuildAIListComponent list{};
    Seed(list);
    Check(list.Construct005FD350() == &list, "0x005FD350 returns the list object");
    CheckBaseObject(list, "0x005FD350 installs the list vtable");

    BuildAIComponent component{};
    Seed(component);
    Check(component.Construct005FC310(kOwnerId, kIgnoredArgument008) == &component, "0x005FC310 returns the BuildAI component");
    Check(component.vtablePointer == kBuildAIObjectVtable, "0x005FC310 installs the BuildAI vtable");
    Check(component.baseObject.moduleTypeId == kBuildAIModuleTypeId, "0x005FC310 stores module type 0x3E9 in the identity object");
    Check(std::strcmp(component.baseObject.name, "Build AI") == 0, "0x005FC310 stores the retail BuildAI identity name");
    Check(component.ownerId == kOwnerId, "0x005FC310 stores its first argument as the owner ID");
    Check(copyCalls.size() == 1 && copyCalls[0].destination == component.baseObject.name && copyCalls[0].source == "Build AI" &&
              copyCalls[0].count == 0x3F,
          "0x005FC310 performs one bounded 0x3F-byte BuildAI identity copy");
    Check(std::strcmp(component.ownerName, "Unknown") == 0, "0x005FC310 leaves the common identity owner name unchanged");
    CheckBaseObject(component.fieldF0, "0x005FC310 initializes the embedded list through 0x005FD350");
    Check(component.field1A0 == 0xA5A5A5A5u, "0x005FC310 leaves +0x1A0 unchanged");
    Check(component.field1A4 == 0, "0x005FC310 clears +0x1A4");
    const char *expectedTextRegions[4] = {"", kNoneText, kNoneText, kNoneText};
    for (std::size_t index = 0; index < 4; ++index) {
        const char *region = component.field1A8[index];
        const std::size_t copiedLength = std::strlen(expectedTextRegions[index]) + 1;
        Check(std::strncmp(region, expectedTextRegions[index], copiedLength) == 0,
              "0x005FC310 writes one empty region followed by three retail None regions");
        Check(std::all_of(region + copiedLength, region + 0x101, [](char value) { return static_cast<std::uint8_t>(value) == kFill; }),
              "0x005FC310 leaves the remainder of each +0x1A8-series text region unchanged");
    }
    Check(std::all_of(std::begin(component.field5AC), std::end(component.field5AC), [](std::uint32_t value) { return value == 0; }),
          "0x005FC310 clears the five +0x5AC-series fields and reserves +0x5C0 for its caller");

    std::cout << "PASS: BuildAI constructors at 0x005FC310 and 0x005FD350\n";
    return 0;
}
