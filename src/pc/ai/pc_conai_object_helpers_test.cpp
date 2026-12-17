#include "conai.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using aoe2::pc::ConAIComponent;
using aoe2::pc::ConAIObject;

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kFill = 0xA5;
constexpr std::size_t kTextSpan = 0x40;
constexpr std::size_t kCopiedTextSpan = 0x3F;
void *kBaseVtable = reinterpret_cast<void *>(0x00649804);
void *kDerivedVtable = reinterpret_cast<void *>(0x006495A0);

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void Seed(ConAIObject &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kFill);
}

void CheckPreservedTail(const ConAIObject &object, const char *what) {
    Check(std::all_of(object.field10 + 1, object.field10 + kTextSpan, [](char value) { return static_cast<std::uint8_t>(value) == kFill; }), what);
}

void CheckBoundedText(const ConAIObject &object, const char *expected, const char *what) {
    Check(std::strcmp(object.field10, expected) == 0, what);
    Check(std::all_of(object.field10 + std::strlen(expected) + 1, object.field10 + kCopiedTextSpan, [](char value) { return value == '\0'; }), what);
    Check(static_cast<std::uint8_t>(object.field10[kCopiedTextSpan]) == kFill, "the 0x3F-byte text copy leaves the final text byte unchanged");
}

void CheckCopiedText(const ConAIObject &object, const char *expected, const char *what) {
    Check(std::strcmp(object.field10, expected) == 0, what);
    Check(std::all_of(object.field10 + std::strlen(expected) + 1, object.field10 + kTextSpan,
                      [](char value) { return static_cast<std::uint8_t>(value) == kFill; }),
          what);
}

struct DestroyCall {
    ConAIObject *object;
    std::uint32_t flags;
};

std::vector<DestroyCall> destroyCalls;
std::vector<void *> freeCalls;
std::vector<std::string> copyCalls;

void __fastcall RecordDestroy(ConAIObject *object, std::uint32_t, std::uint32_t flags) {
    destroyCalls.push_back({object, flags});
}

} // namespace

extern "C" {

void FreeMemory_006137BE(void *pointer) {
    freeCalls.push_back(pointer);
}

char *CopyBoundedText_00614D60(char *destination, const char *source, std::uint32_t count) {
    copyCalls.push_back(std::string(source) + "|" + std::to_string(count));
    for (std::uint32_t index = 0; index < count; ++index) {
        if (*source == '\0') {
            destination[index] = '\0';
        } else {
            destination[index] = *source++;
        }
    }
    return destination;
}

} // extern "C"

int main() {
    static_assert(offsetof(ConAIObject, field04) == 0x004);
    static_assert(offsetof(ConAIObject, field08) == 0x008);
    static_assert(offsetof(ConAIObject, field0C) == 0x00C);
    static_assert(offsetof(ConAIObject, field10) == 0x010);
    static_assert(sizeof(ConAIObject::field10) == 0x040);
    static_assert(offsetof(ConAIObject, field50) == 0x050);
    static_assert(offsetof(ConAIObject, field54) == 0x054);
    static_assert(offsetof(ConAIObject, field58) == 0x058);
    static_assert(offsetof(ConAIObject, field5C) == 0x05C);
    static_assert(offsetof(ConAIObject, field60) == 0x060);
    static_assert(offsetof(ConAIObject, field64) == 0x064);
    static_assert(offsetof(ConAIObject, field68) == 0x068);
    static_assert(offsetof(ConAIObject, field6C) == 0x06C);
    static_assert(offsetof(ConAIObject, field70) == 0x070);
    static_assert(offsetof(ConAIObject, field74) == 0x074);
    static_assert(offsetof(ConAIObject, field78) == 0x078);
    static_assert(offsetof(ConAIObject, field7C) == 0x07C);
    static_assert(sizeof(ConAIObject) == 0x80);

    ConAIObject object{};
    Seed(object);
    ConAIObject *defaultResult = object.Construct005FD640();
    Check(defaultResult == &object, "0x005FD640 returns the base object");
    Check(object.vtablePointer == kBaseVtable, "0x005FD640 installs the base vtable");
    Check(object.field04 == 0xFFFFFFFFu && object.field08 == 0xFFFFFFFFu && object.field0C == 0xFFFFFFFFu,
          "0x005FD640 initializes the three identifier fields to -1");
    Check(object.field10[0] == '\0', "0x005FD640 terminates the text buffer");
    CheckPreservedTail(object, "0x005FD640 leaves the rest of the text buffer unchanged");
    Check(object.field50 == 0.0f && object.field54 == 0.0f && object.field58 == 0.0f && object.field5C == 0.0f && object.field60 == 0.0f &&
              object.field64 == 0.0f && object.field68 == 0,
          "0x005FD640 clears the six float fields and the field at +0x68");
    Check(object.field6C == reinterpret_cast<void *>(0xA5A5A5A5u) && object.field70 == reinterpret_cast<void *>(0xA5A5A5A5u) &&
              object.field74 == 0xA5A5A5A5u && object.field78 == 0xA5A5A5A5u && object.field7C == 0xA5A5A5A5u,
          "0x005FD640 leaves the derived link and counter fields unchanged");

    Seed(object);
    ConAIObject *parameterizedResult = object.Construct005FD6C0(0x11, 0x22, 0x33, "Alpha", 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f);
    Check(parameterizedResult == &object, "0x005FD6C0 returns the base object");
    Check(object.vtablePointer == kBaseVtable, "0x005FD6C0 installs the base vtable");
    Check(object.field04 == 0x11 && object.field08 == 0x22 && object.field0C == 0x33, "0x005FD6C0 stores its first three integer arguments");
    CheckBoundedText(object, "Alpha", "0x005FD6C0 copies and zero-pads 0x3F text bytes");
    Check(copyCalls.size() == 1 && copyCalls[0] == "Alpha|63", "0x005FD6C0 calls the bounded text helper once");
    Check(object.field50 == 1.0f && object.field54 == 2.0f && object.field58 == 3.0f && object.field5C == 4.0f && object.field60 == 5.0f &&
              object.field64 == 6.0f && object.field68 == 0,
          "0x005FD6C0 stores its six float fields and clears +0x68");
    Check(object.field6C == reinterpret_cast<void *>(0xA5A5A5A5u) && object.field70 == reinterpret_cast<void *>(0xA5A5A5A5u),
          "0x005FD6C0 leaves the derived link fields unchanged");

    ConAIObject source{};
    source.field04 = 0x44;
    source.field08 = 0x55;
    source.field0C = 0x66;
    std::strcpy(source.field10, "Gamma");
    source.field50 = 7.0f;
    source.field54 = 8.0f;
    source.field58 = 9.0f;
    source.field5C = 10.0f;
    source.field60 = 11.0f;
    source.field64 = 12.0f;
    source.field68 = 13;
    Seed(object);
    ConAIObject *copyResult = object.ConstructCopy005FD730(&source);
    Check(copyResult == &object, "0x005FD730 returns the destination base object");
    Check(object.vtablePointer == kBaseVtable, "0x005FD730 installs the base vtable");
    Check(object.field04 == 0x44 && object.field08 == 0x55 && object.field0C == 0x66, "0x005FD730 copies the three identifier fields");
    CheckCopiedText(object, "Gamma", "0x005FD730 copies only the source text and its terminator");
    Check(object.field50 == 7.0f && object.field54 == 8.0f && object.field58 == 9.0f && object.field5C == 10.0f && object.field60 == 11.0f &&
              object.field64 == 12.0f && object.field68 == 13,
          "0x005FD730 copies the six float fields and +0x68");
    Check(object.field6C == reinterpret_cast<void *>(0xA5A5A5A5u) && object.field70 == reinterpret_cast<void *>(0xA5A5A5A5u),
          "0x005FD730 leaves the derived link fields unchanged");

    Seed(object);
    object.vtablePointer = reinterpret_cast<void *>(0x00BAD00);
    object.field6C = &source;
    object.field70 = &source;
    object.field74 = 1;
    object.field78 = 2;
    object.field7C = 3;
    ConAIObject *scalarBaseResult = &object;
    object.ScalarDestroy005FD7B0();
    Check(scalarBaseResult == &object, "0x005FD7B0 returns the base object");
    Check(object.vtablePointer == kBaseVtable, "0x005FD7B0 installs the base vtable");
    Check(object.field6C == &source && object.field70 == &source && object.field74 == 1 && object.field78 == 2 && object.field7C == 3,
          "0x005FD7B0 changes only the vtable");

    Seed(object);
    object.vtablePointer = reinterpret_cast<void *>(0x00BAD00);
    ConAIObject *baseDeleteZeroResult = object.DeletingDestroy005FD6A0(0);
    Check(baseDeleteZeroResult == &object, "0x005FD6A0 returns the base object with flags zero");
    Check(object.vtablePointer == kBaseVtable, "0x005FD6A0 restores the base vtable");
    Check(freeCalls.empty(), "0x005FD6A0 does not free with flags zero");

    Seed(object);
    object.vtablePointer = reinterpret_cast<void *>(0x00BAD00);
    ConAIObject *baseDeleteOneResult = object.DeletingDestroy005FD6A0(1);
    Check(baseDeleteOneResult == &object, "0x005FD6A0 returns the base object with flags one");
    Check(object.vtablePointer == kBaseVtable, "0x005FD6A0 restores the base vtable before freeing");
    Check(freeCalls.size() == 1 && freeCalls[0] == &object, "0x005FD6A0 passes the base object to the free helper when bit zero is set");
    freeCalls.clear();

    Seed(object);
    ConAIObject *derivedDefaultResult = object.Construct005FC160();
    Check(derivedDefaultResult == &object, "0x005FC160 returns the derived object");
    Check(object.vtablePointer == kDerivedVtable, "0x005FC160 installs the derived vtable");
    Check(object.field04 == 0xFFFFFFFFu && object.field08 == 0xFFFFFFFFu && object.field0C == 0xFFFFFFFFu,
          "0x005FC160 constructs the base identifier fields through 0x005FD640");
    Check(object.field10[0] == '\0', "0x005FC160 constructs the base text through 0x005FD640");
    CheckPreservedTail(object, "0x005FC160 preserves the uncopied base text bytes");
    Check(object.field50 == 0.0f && object.field54 == 0.0f && object.field58 == 0.0f && object.field5C == 0.0f && object.field60 == 0.0f &&
              object.field64 == 0.0f && object.field68 == 0,
          "0x005FC160 clears the base float fields and +0x68");
    Check(object.field6C == nullptr && object.field70 == nullptr && object.field74 == 0 && object.field78 == 0 && object.field7C == 0,
          "0x005FC160 clears the derived link and counter fields");

    Seed(object);
    ConAIObject *derivedParameterizedResult = object.Construct005FC1B0(14.0f, 15.0f, 16.0f, 17.0f, 18.0f, 19.0f, 0x77, "Delta");
    Check(derivedParameterizedResult == &object, "0x005FC1B0 returns the derived object");
    Check(object.vtablePointer == kDerivedVtable, "0x005FC1B0 installs the derived vtable");
    Check(object.field04 == 0x77 && object.field08 == 0xFFFFFFFFu && object.field0C == 0xFFFFFFFFu,
          "0x005FC1B0 stores its seventh argument and fixes the other two identifiers to -1");
    CheckBoundedText(object, "Delta", "0x005FC1B0 copies and zero-pads its text argument");
    Check(copyCalls.size() == 2 && copyCalls[1] == "Delta|63", "0x005FC1B0 calls the bounded text helper once");
    Check(object.field50 == 14.0f && object.field54 == 15.0f && object.field58 == 16.0f && object.field5C == 17.0f && object.field60 == 18.0f &&
              object.field64 == 19.0f && object.field68 == 0,
          "0x005FC1B0 stores its first six arguments in the base float fields");
    Check(object.field6C == nullptr && object.field70 == nullptr && object.field74 == 0 && object.field78 == 0 && object.field7C == 0,
          "0x005FC1B0 clears the derived link and counter fields");

    source.field04 = 0x88;
    source.field08 = 0x99;
    source.field0C = 0xAA;
    std::strcpy(source.field10, "Epsilon");
    source.field50 = 20.0f;
    source.field54 = 21.0f;
    source.field58 = 22.0f;
    source.field5C = 23.0f;
    source.field60 = 24.0f;
    source.field64 = 25.0f;
    source.field68 = 26;
    source.field6C = &object;
    source.field70 = &source;
    source.field74 = 27;
    source.field78 = 28;
    source.field7C = 29;
    Seed(object);
    ConAIObject *derivedCopyResult = object.ConstructCopy005FC210(&source);
    Check(derivedCopyResult == &object, "0x005FC210 returns the derived destination object");
    Check(object.vtablePointer == kDerivedVtable, "0x005FC210 installs the derived vtable");
    Check(object.field04 == 0x88 && object.field08 == 0x99 && object.field0C == 0xAA,
          "0x005FC210 copies the base identifier fields through 0x005FD730");
    CheckCopiedText(object, "Epsilon", "0x005FC210 copies only the source text and its terminator");
    Check(object.field50 == 20.0f && object.field54 == 21.0f && object.field58 == 22.0f && object.field5C == 23.0f && object.field60 == 24.0f &&
              object.field64 == 25.0f && object.field68 == 26,
          "0x005FC210 copies the six base float fields and +0x68");
    Check(object.field6C == nullptr && object.field70 == nullptr, "0x005FC210 clears both derived list links");
    Check(object.field74 == 27 && object.field78 == 28 && object.field7C == 29, "0x005FC210 copies the three derived value fields");

    Seed(object);
    object.vtablePointer = reinterpret_cast<void *>(0x00BAD00);
    object.field6C = &source;
    object.field70 = &source;
    object.field74 = 30;
    object.field78 = 31;
    object.field7C = 32;
    object.ScalarDestroy005FC250();
    Check(object.vtablePointer == kBaseVtable, "0x005FC250 tail-transfers to the base scalar destructor and restores the base vtable");
    Check(object.field6C == nullptr && object.field70 == nullptr, "0x005FC250 clears both derived list links");
    Check(object.field74 == 30 && object.field78 == 31 && object.field7C == 32, "0x005FC250 preserves the three derived value fields");

    Seed(object);
    object.vtablePointer = reinterpret_cast<void *>(0x00BAD00);
    ConAIObject *derivedDeleteZeroResult = object.DeletingDestroy005FC190(0);
    Check(derivedDeleteZeroResult == &object, "0x005FC190 returns the derived object with flags zero");
    Check(object.vtablePointer == kBaseVtable, "0x005FC190 restores the base vtable with flags zero");
    Check(freeCalls.empty(), "0x005FC190 does not free with flags zero");

    Seed(object);
    object.vtablePointer = reinterpret_cast<void *>(0x00BAD00);
    ConAIObject *derivedDeleteOneResult = object.DeletingDestroy005FC190(1);
    Check(derivedDeleteOneResult == &object, "0x005FC190 returns the derived object with flags one");
    Check(object.vtablePointer == kBaseVtable, "0x005FC190 restores the base vtable before freeing");
    Check(freeCalls.size() == 1 && freeCalls[0] == &object, "0x005FC190 passes the derived object to the free helper when bit zero is set");
    freeCalls.clear();

    object.field10[0] = 'Z';
    object.field10[1] = '\0';
    Check(object.GetText005FD7C0() == object.field10, "0x005FD7C0 returns the text pointer at +0x10");
    object.field50 = 1.0f;
    object.field54 = 2.0f;
    object.field58 = 3.0f;
    object.field5C = 4.0f;
    object.field60 = 5.0f;
    object.field64 = 6.0f;
    object.field68 = 7;
    Check(object.GetField50_005FD7D0() == 1.0f, "0x005FD7D0 returns +0x50");
    Check(object.GetField54_005FD7E0() == 2.0f, "0x005FD7E0 returns +0x54");
    Check(object.GetField58_005FD7F0() == 3.0f, "0x005FD7F0 returns +0x58");
    Check(object.GetField5C_005FD800() == 4.0f, "0x005FD800 returns +0x5C");
    Check(object.GetField60_005FD810() == 5.0f, "0x005FD810 returns +0x60");
    Check(object.GetField64_005FD820() == 6.0f, "0x005FD820 returns +0x64");
    Check(object.GetField68_005FD830() == 7, "0x005FD830 returns +0x68");
    object.SetField50_005FD840(8.0f);
    Check(object.field50 == 8.0f, "0x005FD840 stores its argument at +0x50");

    ConAIObject equalLeft{};
    ConAIObject equalRight{};
    equalLeft.field50 = 1.0f;
    equalLeft.field54 = 2.0f;
    equalRight.field50 = 1.0f;
    equalRight.field54 = 2.0f;
    Check(ConAIObject::AreFieldsEqual005FC270(equalLeft, equalRight), "0x005FC270 returns true when +0x50 and +0x54 both match");
    equalRight.field54 = 3.0f;
    Check(!ConAIObject::AreFieldsEqual005FC270(equalLeft, equalRight), "0x005FC270 returns false when +0x54 differs");
    equalRight.field54 = 2.0f;
    equalRight.field50 = 4.0f;
    Check(!ConAIObject::AreFieldsEqual005FC270(equalLeft, equalRight), "0x005FC270 returns false when +0x50 differs");

    object.field74 = 0;
    object.field78 = 0;
    object.field7C = 0;
    object.SetField74_005FC2B0(9);
    object.SetField78_005FC2C0(10);
    object.IncrementField7C_005FC2D0();
    Check(object.field74 == 9 && object.field78 == 10 && object.GetField7C_005FC2A0() == 1,
          "0x005FC2B0, 0x005FC2C0, 0x005FC2A0, and 0x005FC2D0 store and read the derived fields");
    object.IncrementField7C_005FC2D0();
    Check(object.field7C == 2, "0x005FC2D0 increments +0x7C");
    object.DecrementField7C_005FC2E0();
    Check(object.field7C == 1, "0x005FC2E0 decrements a positive +0x7C");
    object.field7C = 0;
    object.DecrementField7C_005FC2E0();
    Check(object.field7C == 0, "0x005FC2E0 clamps a negative decrement result to zero");
    object.SetField7C_005FC300(11);
    Check(object.field7C == 11, "0x005FC300 stores its argument at +0x7C");

    destroyCalls.clear();
    ConAIComponent component{};
    std::vector<ConAIObject> nodes(3);
    void *fakeVtable[1] = {reinterpret_cast<void *>(&RecordDestroy)};
    for (ConAIObject &node : nodes) {
        node.vtablePointer = fakeVtable;
    }
    component.fieldF0 = 3;
    component.fieldF4.field6C = &nodes[0];
    component.fieldF4.field70 = &nodes[2];
    nodes[0].field6C = &nodes[1];
    nodes[1].field6C = &nodes[2];
    nodes[2].field6C = &component.fieldF4;
    component.DestroyFirstList005FC0C0();
    Check(destroyCalls.size() == 3, "0x005FC0C0 destroys all three first-list nodes");
    Check(destroyCalls[0].object == &nodes[0] && destroyCalls[0].flags == 1 && destroyCalls[1].object == &nodes[1] && destroyCalls[1].flags == 1 &&
              destroyCalls[2].object == &nodes[2] && destroyCalls[2].flags == 1,
          "0x005FC0C0 traverses the first list from oldest to newest and invokes each deleting destructor with flags one");
    Check(component.fieldF0 == 0, "0x005FC0C0 clears the first list count");
    Check(component.fieldF4.field6C == &component.fieldF4 && component.fieldF4.field70 == &component.fieldF4,
          "0x005FC0C0 resets both first-list sentinel links");

    destroyCalls.clear();
    destroyCalls.clear();
    component.fieldF0 = 0;
    component.fieldF4.field6C = &nodes[0];
    component.fieldF4.field70 = &nodes[2];
    nodes[0].field6C = &nodes[1];
    nodes[1].field6C = &nodes[2];
    nodes[2].field6C = &component.fieldF4;
    component.DestroyFirstList005FC0C0();
    Check(destroyCalls.size() == 3, "0x005FC0C0 ignores a zero first-list count when traversal links exist");
    Check(component.fieldF0 == 0 && component.fieldF4.field6C == &component.fieldF4 && component.fieldF4.field70 == &component.fieldF4,
          "0x005FC0C0 still resets the first-list sentinel after a zero count");
    destroyCalls.clear();
    component.field174 = 0;
    component.field178.field6C = reinterpret_cast<void *>(0x12345678u);
    component.field178.field70 = reinterpret_cast<void *>(0x87654321u);
    component.DestroySecondList005FC110();
    Check(destroyCalls.empty(), "0x005FC110 skips traversal when +0x174 is zero");
    Check(component.field178.field6C == reinterpret_cast<void *>(0x12345678u) &&
              component.field178.field70 == reinterpret_cast<void *>(0x87654321u) && component.field174 == 0,
          "0x005FC110 leaves the second-list sentinel unchanged when its count is zero");

    destroyCalls.clear();
    component.field174 = -3;
    component.field178.field6C = &nodes[0];
    component.field178.field70 = &nodes[2];
    nodes[0].field6C = &nodes[1];
    nodes[1].field6C = &nodes[2];
    nodes[2].field6C = &component.field178;
    component.DestroySecondList005FC110();
    Check(destroyCalls.size() == 3, "0x005FC110 traverses when its signed count is negative");
    Check(destroyCalls[0].object == &nodes[0] && destroyCalls[1].object == &nodes[1] && destroyCalls[2].object == &nodes[2],
          "0x005FC110 retains the oldest-to-newest order for a negative count");
    Check(component.field174 == 0 && component.field178.field6C == &component.field178 && component.field178.field70 == &component.field178,
          "0x005FC110 resets the second-list sentinel after a negative count");
    destroyCalls.clear();
    component.field174 = 3;
    component.field178.field6C = &nodes[0];
    component.field178.field70 = &nodes[2];
    nodes[0].field6C = &nodes[1];
    nodes[1].field6C = &nodes[2];
    nodes[2].field6C = &component.field178;
    component.DestroySecondList005FC110();
    Check(destroyCalls.size() == 3, "0x005FC110 destroys all three second-list nodes");
    Check(destroyCalls[0].object == &nodes[0] && destroyCalls[0].flags == 1 && destroyCalls[1].object == &nodes[1] && destroyCalls[1].flags == 1 &&
              destroyCalls[2].object == &nodes[2] && destroyCalls[2].flags == 1,
          "0x005FC110 traverses the second list from oldest to newest and invokes each deleting destructor with flags one");
    Check(component.field174 == 0, "0x005FC110 clears the second list count");
    Check(component.field178.field6C == &component.field178 && component.field178.field70 == &component.field178,
          "0x005FC110 resets both second-list sentinel links");

    return 0;
}
