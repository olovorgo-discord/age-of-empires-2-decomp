// Behavior test for the PC AI object family:
//   0x0048A030 Resource AI component constructor
//   0x0048A070 Resource AI deleting destructor
//   0x0048A090 Resource AI alternate constructor
//   0x0048A110 Resource AI scalar destructor
//   0x005F5B90 Trade AI component constructor
//   0x005F5BD0 Trade AI deleting destructor
//   0x005F5BF0 Trade AI alternate constructor
//   0x005F5C20 Trade AI scalar destructor
//   0x005F5D90 Tactical AI component constructor
//   0x005F5DC0 Tactical AI deleting destructor
//   0x005F5DE0 Tactical AI scalar destructor
//   0x005F5DF0 Strategy AI component constructor
//   0x005F5E20 Strategy AI deleting destructor
//   0x005F5E40 Strategy AI scalar destructor
//   0x005F6100 embedded base constructor
//   0x005F6160 embedded deleting destructor
//   0x005F6180 embedded scalar destructor
//   0x005F6190 outer deleting destructor
//   0x005F61B0 outer constructor
//   0x005F6250 outer scalar destructor
//   0x005F62A0 owner identifier getter
//   0x005F62B0 owner identifier and name setter
//   0x005F6300 positional-field getter
//   0x005F6310 common-AI history stream toggle
//   0x005F63A0 common-AI history record formatter
//   0x005F6FA0 InfAI component constructor
//   0x005FADA0 ConAI component constructor
//   0x005FAEA0 ConAI deleting destructor
//   0x005FB3D0 ConAI scalar destructor
//   0x005FA470 Diplomacy AI component constructor
//   0x005FA4E0 Diplomacy AI deleting destructor
//   0x005FA500 Diplomacy AI alternate constructor
//   0x005FA5C0 Diplomacy AI scalar destructor
//   0x005F6FD0 InfAI deleting destructor
//   0x005F6FF0 InfAI scalar destructor
//
// History globals are 0x00792A3C and 0x00680A3C.

#include "ai_object_identity.h"
#include "conai.h"
#include "diplomacy_ai.h"
#include "emotional_ai.h"
#include "inf_ai.h"
#include "resource_ai.h"
#include "strategy_ai.h"
#include "tactical_ai.h"
#include "trade_ai.h"

#include <algorithm>
#include <cstddef>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

struct PCAIHistoryStream {
    int stub;
};

struct PCAIHistoryCalendarTime {
    std::uint32_t stamp;
};

namespace {

constexpr int kMismatch = 2;
constexpr PCAIHistoryTimePoint kCurrentTime = 0x12345678;
constexpr std::uint32_t kOwnerId = 7;
constexpr std::uint32_t kMainDecisionModuleTypeId = 0x3E8;
constexpr std::uint32_t kTacticalModuleTypeId = 0x3F1;
constexpr std::uint32_t kTradeModuleTypeId = 0x3F2;
constexpr std::uint32_t kIgnoredConstructorArgument = 0x42424242;
constexpr std::uint32_t kStrategyAIModuleTypeId = 0x3F0;
constexpr std::uint32_t kStrategyAIOwnerId = 0x33;
constexpr std::uint32_t kStrategyAIArgument008 = 0x55667788;
constexpr std::uint32_t kTacticalAIOwnerId = 0x22;
constexpr std::uint32_t kTacticalAIArgument008 = 0x11223344;
constexpr std::uint32_t kTradeAIOwnerId = 0x11;
constexpr std::uint32_t kTradeAIArgument008 = 0xAABBCCDD;
constexpr std::uint32_t kTradeAIAlternateOwnerId = 0x19;
constexpr std::uint32_t kTradeAIUnusedArgument008 = 0x77665544;
constexpr std::uint32_t kConAIModuleTypeId = 0x3EA;
constexpr std::uint32_t kConAIOwnerId = 0x87;
constexpr std::uint32_t kConAIArgument008 = 0x12345678;
constexpr std::uint32_t kConAIAlternateOwnerId = 0xAC;
constexpr std::uint32_t kConAIStreamDescriptor = 0x2468ACE0;
constexpr std::uint32_t kConAIPlanNameLength = 5;
constexpr std::uint32_t kConAIField308 = 0x11111111;
constexpr std::uint32_t kConAIField30C = 0x22222222;
constexpr std::uint32_t kConAIListOneValues[13] = {
    0x1A01, 0x1A02, 0x1A03, 0x1A04, 0x1A05, 0x1A06, 0x1A07, 0x1A08, 0x1A09, 0x1A0A, 0x1A0B, 0x1A0C, 0x1A0D,
};
constexpr std::uint32_t kConAIListTwoValues[13] = {
    0x2B01, 0x2B02, 0x2B03, 0x2B04, 0x2B05, 0x2B06, 0x2B07, 0x2B08, 0x2B09, 0x2B0A, 0x2B0B, 0x2B0C, 0x2B0D,
};
constexpr char kConAIName[] = "ConAI";
constexpr std::uint32_t kDiplomacyAIModuleTypeId = 0x3EB;
constexpr std::uint32_t kDiplomacyAIOwnerId = 0x99;
constexpr std::uint32_t kDiplomacyAIArgument008 = 0x12349ABC;
constexpr std::uint32_t kDiplomacyAIDefaultField = 0x31;
constexpr std::uint32_t kDiplomacyAIAlternateOwnerId = 0xAA;
constexpr std::uint32_t kDiplomacyAIStreamDescriptor = 0x13579BDF;
constexpr std::uint32_t kDiplomacyAIFieldF4Values[10] = {
    0x101, 0x102, 0x103, 0x104, 0x105, 0x106, 0x107, 0x108, 0x109, 0x10A,
};
constexpr std::uint32_t kDiplomacyAIField11CValues[10] = {
    0x201, 0x202, 0x203, 0x204, 0x205, 0x206, 0x207, 0x208, 0x209, 0x20A,
};
constexpr std::uint8_t kDiplomacyAIField144Values[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
constexpr char kDiplomacyAIName[] = "Diplomacy AI";
constexpr std::uint32_t kEmotionalAIModuleTypeId = 0x3EC;
constexpr std::uint32_t kEmotionalAIOwnerId = 0x66;
constexpr std::uint32_t kEmotionalAIArgument008 = 0x77665544;
constexpr std::uint32_t kEmotionalAIDefaultFieldF4 = 0x31;
constexpr std::uint32_t kEmotionalAIAlternateOwnerId = 0x77;
constexpr std::uint32_t kEmotionalAIStreamDescriptor = 0x5678;
constexpr std::uint32_t kEmotionalAITransferredFieldF4Values[6] = {1, 2, 3, 4, 5, 6};
constexpr char kEmotionalAIName[] = "Emotional AI";
constexpr const char *kEmotionalAIStanceNames[6] = {
    "Aggressive", "Compassionate", "Defensive", "Friendly", "Passive", "Vengeful",
};
constexpr std::uint32_t kInfAIModuleTypeId = 0x3ED;
constexpr std::uint32_t kInfAIOwnerId = 0x44;
constexpr std::uint32_t kInfAIArgument008 = 0x1234ABCD;
constexpr std::uint32_t kResourceAIModuleTypeId = 0x3EF;
constexpr std::uint32_t kResourceAIOwnerId = 0x55;
constexpr std::uint32_t kResourceAIFieldF4Value = 0x1C;
constexpr std::uint32_t kResourceAIUnreadArgument00C = 0xAA11BB22;
constexpr std::uint32_t kResourceAIUnreadArgument010 = 0x77;
constexpr std::uint32_t kResourceAIUnreadArgument014 = 0x12345678;
constexpr std::uint32_t kResourceAIUnreadArgument018 = 0x9ABCDEF0;
constexpr std::uint32_t kResourceAIAlternateOwnerId = 0x88;
constexpr std::uint32_t kResourceAIStreamDescriptor = 0x1234;
constexpr std::uint32_t kResourceAITransferredValueF4 = 5;
constexpr char kResourceAIName[] = "Resource AI";
constexpr char kAbbreviatedResourceAIName[] = "ResAI";
constexpr char kInfAIName[] = "InfAI";
constexpr char kTacticalAIName[] = "TacAI";
constexpr char kTradeAIName[] = "Trade AI";
constexpr char kStrategyAIName[] = "Strategy AI";
constexpr char kBaseName[] = "Main Decision AI";
constexpr char kOwnerName[] = "Blue Player";
constexpr char kFormattedTime[] = "Mon Jan 01 12:34:56 2026";
constexpr char kAIHistoryPath[] = "c:\\aoeai.txt";
constexpr char kAIHistoryOpenMode[] = "wa";
constexpr char kAIHistoryDetailFormat[] = "P#%d %s: %s\n";
void *kOuterAIObjectVtable = reinterpret_cast<void *>(0x00648EE4);
void *kEmbeddedAIObjectVtable = reinterpret_cast<void *>(0x00648EE0);
void *kStrategyAIObjectVtable = reinterpret_cast<void *>(0x00648BA0);
void *kTacticalAIObjectVtable = reinterpret_cast<void *>(0x00648AE4);
void *kTradeAIObjectVtable = reinterpret_cast<void *>(0x00648924);
void *kInfAIObjectVtable = reinterpret_cast<void *>(0x00649100);
void *kConAIObjectVtable = reinterpret_cast<void *>(0x006494C4);
void *kConAIInlineObjectVtable = reinterpret_cast<void *>(0x006495A0);
void *kDiplomacyAIObjectVtable = reinterpret_cast<void *>(0x00649404);
void *kEmotionalAIObjectVtable = reinterpret_cast<void *>(0x00649344);
void *kResourceAIObjectVtable = reinterpret_cast<void *>(0x0063996C);
void *kCorruptAIObjectVtable = reinterpret_cast<void *>(0x00BAD00);
constexpr char kAIHistoryIdOnlyFormat[] = "P#%d\n";
constexpr char kAIHistoryStartupFormat[] = "Common AI History File Started %s";

void Check(bool condition, const char *what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        std::fflush(stderr);
        throw kMismatch;
    }
}

struct DependencyEvent {
    std::string kind;
    std::string text;
};

bool operator==(const DependencyEvent &left, const DependencyEvent &right) {
    return left.kind == right.kind && left.text == right.text;
}

std::vector<DependencyEvent> events;
std::vector<void *> freedPointers;
std::vector<std::uint8_t> guardedReadBytes;
std::size_t guardedReadPosition = 0;
std::vector<aoe2::pc::ConAIObject> allocatedConAIObjects;
PCAIHistoryStream fakeStream{0x12345678};
PCAIHistoryStream *nextOpenResult = &fakeStream;
PCAIHistoryCalendarTime fakeCalendarTime{0xA1B2C3D4};

void Record(const std::string &kind, const std::string &text = "") {
    events.push_back({kind, text});
}

void ResetHistoryDependencies(PCAIHistoryStream *initialStream = nullptr) {
    events.clear();
    freedPointers.clear();
    guardedReadBytes.clear();
    guardedReadPosition = 0;
    CommonAIHistoryStream_00792A3C = initialStream;
    CommonAIHistoryFilterOwnerId_00680A3C = -1;
    nextOpenResult = &fakeStream;
}

void CheckEvent(size_t index, const char *kind, const std::string &text) {
    Check(events.size() > index, "history dependency event exists");
    Check(events[index].kind == kind, "history dependency event kind matches");
    Check(events[index].text == text, "history dependency event text matches");
}

void CheckPrefix(const char *actual, std::string_view expected, std::size_t span, const char *what) {
    const bool prefixMatches = std::equal(expected.begin(), expected.end(), actual, actual + expected.size()) &&
                               std::all_of(actual + expected.size(), actual + span, [](char value) { return value == '\0'; });
    Check(prefixMatches, what);
}

void CheckEmotionalStanceStrings(aoe2::pc::EmotionalAIComponent &emotional) {
    for (std::size_t index = 0; index < 6; ++index) {
        const char *expected = kEmotionalAIStanceNames[index];
        const std::size_t copiedLength = std::strlen(expected) + 1;
        const char *actual = emotional.field10C[index];

        Check(std::memcmp(actual, expected, copiedLength) == 0, "the Emotional AI constructor copies each retail stance string and its terminator");
        Check(std::all_of(actual + copiedLength, actual + sizeof(emotional.field10C[index]), [](char value) { return value == '#'; }),
              "each Emotional AI stance buffer preserves its uncopied tail");
    }
}

std::string PointerText(const void *pointer) {
    return std::to_string(reinterpret_cast<std::uintptr_t>(pointer));
}

std::uint32_t FloatBits(float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

void AppendGuardedU32(std::uint32_t value) {
    guardedReadBytes.insert(guardedReadBytes.end(), reinterpret_cast<const std::uint8_t *>(&value),
                            reinterpret_cast<const std::uint8_t *>(&value) + sizeof(value));
}

void AppendGuardedTextWithoutTerminator(const char *text) {
    const std::size_t length = std::strlen(text);
    guardedReadBytes.insert(guardedReadBytes.end(), text, text + length);
}

std::string SerializedConAIEventText(aoe2::pc::ConAIObject *object, std::uint32_t value1, std::uint32_t value2, std::uint32_t value3,
                                     std::uint32_t value4, std::uint32_t value5, std::uint32_t value6, std::uint32_t value7, const char *text) {
    return PointerText(object) + "|" + std::to_string(value1) + "|" + std::to_string(value2) + "|" + std::to_string(value3) + "|" +
           std::to_string(value4) + "|" + std::to_string(value5) + "|" + std::to_string(value6) + "|" + std::to_string(value7) + "|" + text;
}

void SeedAlternateConAIReads() {
    guardedReadBytes.clear();
    guardedReadPosition = 0;
    AppendGuardedU32(2);
    AppendGuardedU32(kConAIPlanNameLength);
    AppendGuardedTextWithoutTerminator("North");
    AppendGuardedU32(FloatBits(-1.5f));
    AppendGuardedU32(FloatBits(-2.5f));
    AppendGuardedU32(FloatBits(-3.5f));
    AppendGuardedU32(kConAIField308);
    AppendGuardedU32(kConAIField30C);

    AppendGuardedU32(5);
    AppendGuardedTextWithoutTerminator("Alpha");
    for (std::uint32_t value : kConAIListOneValues) {
        AppendGuardedU32(value);
    }
    AppendGuardedU32(4);
    AppendGuardedTextWithoutTerminator("Beta");
    for (std::uint32_t value : kConAIListOneValues) {
        AppendGuardedU32(value + 0x100);
    }
    AppendGuardedU32(1);
    AppendGuardedU32(5);
    AppendGuardedTextWithoutTerminator("Gamma");
    for (std::uint32_t value : kConAIListTwoValues) {
        AppendGuardedU32(value);
    }
}

std::size_t CountEvents(const char *kind) {
    return static_cast<std::size_t>(std::count_if(events.begin(), events.end(), [kind](const DependencyEvent &event) { return event.kind == kind; }));
}

void CheckUncopiedOwnerNameByte(const char *ownerName, std::size_t copiedLength, const char *what) {
    Check(ownerName[copiedLength] == '#', what);
}

void VerifyLayoutContracts() {
    static_assert(offsetof(aoe2::pc::AIObjectEmbedded, vtablePointer) == 0x000);
    static_assert(offsetof(aoe2::pc::AIObjectEmbedded, moduleTypeId) == 0x004);
    static_assert(offsetof(aoe2::pc::AIObjectEmbedded, name) == 0x008);
    static_assert(sizeof(aoe2::pc::AIObjectEmbedded::name) == 0x40);
    static_assert(sizeof(aoe2::pc::AIObjectEmbedded) == 0x048);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, baseObject) == 0x004);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, ownerId) == 0x04C);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, ownerName) == 0x050);
    static_assert(sizeof(aoe2::pc::AIObjectIdentity::ownerName) == 0x040);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, field90) == 0x090);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, field94) == 0x094);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, field98) == 0x098);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, historyLoggingEnabled) == 0x09C);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, fieldA0) == 0x0A0);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, fieldA4) == 0x0A4);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, fieldE4) == 0x0E4);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, fieldE8) == 0x0E8);
    static_assert(offsetof(aoe2::pc::AIObjectIdentity, fieldEC) == 0x0EC);
    static_assert(sizeof(aoe2::pc::AIObjectIdentity) == 0x0F0);
    static_assert(offsetof(aoe2::pc::TradeAIComponent, fieldF0) == 0x0F0);
    static_assert(sizeof(aoe2::pc::TradeAIComponent) == 0x0F4);
    static_assert(offsetof(aoe2::pc::ConAIObject, field6C) == 0x6C);
    static_assert(offsetof(aoe2::pc::ConAIObject, field70) == 0x70);
    static_assert(offsetof(aoe2::pc::ConAIObject, field74) == 0x74);
    static_assert(offsetof(aoe2::pc::ConAIObject, field78) == 0x78);
    static_assert(offsetof(aoe2::pc::ConAIObject, field7C) == 0x7C);
    static_assert(sizeof(aoe2::pc::ConAIObject) == 0x80);
    static_assert(offsetof(aoe2::pc::ConAIComponent, fieldF0) == 0x0F0);
    static_assert(offsetof(aoe2::pc::ConAIComponent, fieldF4) == 0x0F4);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field174) == 0x174);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field178) == 0x178);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field1F8) == 0x1F8);
    static_assert(sizeof(aoe2::pc::ConAIComponent::field1F8) == 0x104);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field2FC) == 0x2FC);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field300) == 0x300);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field304) == 0x304);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field308) == 0x308);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field30C) == 0x30C);
    static_assert(offsetof(aoe2::pc::ConAIComponent, field310) == 0x310);
    static_assert(sizeof(aoe2::pc::ConAIComponent) == 0x314);
    static_assert(offsetof(aoe2::pc::DiplomacyAIComponent, fieldF0) == 0x0F0);
    static_assert(offsetof(aoe2::pc::DiplomacyAIComponent, fieldF4) == 0x0F4);
    static_assert(sizeof(aoe2::pc::DiplomacyAIComponent::fieldF4) == 0x28);
    static_assert(offsetof(aoe2::pc::DiplomacyAIComponent, field11C) == 0x11C);
    static_assert(sizeof(aoe2::pc::DiplomacyAIComponent::field11C) == 0x28);
    static_assert(offsetof(aoe2::pc::DiplomacyAIComponent, field144) == 0x144);
    static_assert(sizeof(aoe2::pc::DiplomacyAIComponent::field144) == 0x0A);
    static_assert(offsetof(aoe2::pc::DiplomacyAIComponent, reserved014E) == 0x14E);
    static_assert(sizeof(aoe2::pc::DiplomacyAIComponent::reserved014E) == 0x02);
    static_assert(offsetof(aoe2::pc::DiplomacyAIComponent, field150) == 0x150);
    static_assert(sizeof(aoe2::pc::DiplomacyAIComponent) == 0x154);
    static_assert(offsetof(aoe2::pc::EmotionalAIComponent, fieldF0) == 0x0F0);
    static_assert(offsetof(aoe2::pc::EmotionalAIComponent, fieldF4) == 0x0F4);
    static_assert(sizeof(aoe2::pc::EmotionalAIComponent::fieldF4) == 0x18);
    static_assert(offsetof(aoe2::pc::EmotionalAIComponent, field10C) == 0x10C);
    static_assert(sizeof(aoe2::pc::EmotionalAIComponent::field10C) == 0xB4);
    static_assert(sizeof(aoe2::pc::EmotionalAIComponent) == 0x1C0);
}

void SeedIdentity(aoe2::pc::AIObjectIdentity &identity) {
    std::fill(reinterpret_cast<char *>(&identity), reinterpret_cast<char *>(&identity) + sizeof(identity), '#');

    identity.vtablePointer = reinterpret_cast<void *>(0x648EE4);
    identity.baseObject.vtablePointer = reinterpret_cast<void *>(0x648EE0);
    identity.baseObject.moduleTypeId = kMainDecisionModuleTypeId;
    std::memcpy(identity.baseObject.name, kBaseName, sizeof(kBaseName));
    identity.ownerId = kOwnerId;
    std::memcpy(identity.ownerName, kOwnerName, sizeof(kOwnerName));
    identity.field90 = 0x11111111;
    identity.field94 = 0x22222222;
    identity.field98 = 0xABCD1234;
    identity.historyLoggingEnabled = 0;
    identity.fieldA0 = 0xCAFEF00D;
    identity.fieldA4 = 0xA5;
}

} // namespace

extern "C" {

PCAIHistoryStream *CommonAIHistoryStream_00792A3C = nullptr;
std::int32_t CommonAIHistoryFilterOwnerId_00680A3C = -1;

PCAIHistoryStream *OpenAIHistoryStream_006139A1(const char *path, const char *mode) {
    Record("open", std::string(path) + "|" + mode);
    return nextOpenResult;
}

int CloseAIHistoryStream_00613896(PCAIHistoryStream *stream) {
    Record("close", stream == nullptr ? "null" : "stream");
    return 0;
}

std::int32_t GetCurrentAIHistoryTime_00614159(PCAIHistoryTimePoint *timePoint) {
    *timePoint = kCurrentTime;
    Record("now", std::to_string(*timePoint));
    return static_cast<std::int32_t>(*timePoint);
}

PCAIHistoryCalendarTime *ConvertAIHistoryTime_00613FF9(const PCAIHistoryTimePoint *timePoint) {
    Record("local", std::to_string(*timePoint));
    return reinterpret_cast<PCAIHistoryCalendarTime *>(&fakeCalendarTime);
}

const char *FormatAIHistoryTime_0061480B(const PCAIHistoryCalendarTime *calendarTime) {
    Record("format-time", std::to_string(reinterpret_cast<std::uintptr_t>(calendarTime)));
    return kFormattedTime;
}

int FormatAIHistoryText_006154AC(char *destination, const char *format, va_list arguments) {
    const int result = std::vsnprintf(destination, 0x400, format, arguments);
    Record("format-record", destination);
    return result;
}

int WriteAIHistoryRecord_006144AF(PCAIHistoryStream *stream, const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    char output[0x400];
    std::vsnprintf(output, sizeof(output), format, arguments);
    va_end(arguments);
    Record("write", std::string(stream == nullptr ? "null|" : "stream|") + output);
    return static_cast<int>(std::strlen(output));
}

int FlushAIHistoryStream_00617115(PCAIHistoryStream *stream) {
    Record("flush", stream == nullptr ? "null" : "stream");
    return 0;
}

void FreeMemory_006137BE(void *pointer) {
    freedPointers.push_back(pointer);
    Record("free", PointerText(pointer));
}

void ConstructConAIObject_005FC160(aoe2::pc::ConAIObject *object) {
    object->vtablePointer = reinterpret_cast<void *>(0x006495A0);
    object->field6C = nullptr;
    object->field70 = nullptr;
    object->field74 = nullptr;
    object->field78 = nullptr;
    object->field7C = nullptr;
    Record("construct-conai-object", PointerText(object));
}

void DestroyFirstConAIList_005FC0C0(aoe2::pc::ConAIComponent *object) {
    object->fieldF4.field6C = &object->fieldF4;
    object->fieldF4.field70 = &object->fieldF4;
    object->fieldF0 = 0;
    Record("destroy-conai-first-list", PointerText(object));
}

void DestroySecondConAIList_005FC110(aoe2::pc::ConAIComponent *object) {
    if (object->field174 != 0) {
        object->field178.field6C = &object->field178;
        object->field178.field70 = &object->field178;
        object->field174 = 0;
    }
    Record("destroy-conai-second-list", PointerText(object));
}

aoe2::pc::ConAIObject *ConstructSerializedConAIObject_005FC1B0(aoe2::pc::ConAIObject *object, std::uint32_t value1, std::uint32_t value2,
                                                               std::uint32_t value3, std::uint32_t value4, std::uint32_t value5, std::uint32_t value6,
                                                               std::uint32_t value7, const char *text) {
    std::fill(reinterpret_cast<std::uint8_t *>(object), reinterpret_cast<std::uint8_t *>(object) + sizeof(*object), 0xCD);
    object->vtablePointer = reinterpret_cast<void *>(0x006495A0);
    object->field6C = nullptr;
    object->field70 = nullptr;
    object->field74 = nullptr;
    object->field78 = nullptr;
    object->field7C = nullptr;
    Record("construct-conai-item", SerializedConAIEventText(object, value1, value2, value3, value4, value5, value6, value7, text));
    return object;
}

void SetConAIObjectField74_005FC2B0(aoe2::pc::ConAIObject *object, std::uint32_t value) {
    object->field74 = reinterpret_cast<void *>(static_cast<std::uintptr_t>(value));
    Record("set-conai-field74", PointerText(object) + "|" + std::to_string(value));
}

void SetConAIObjectField78_005FC2C0(aoe2::pc::ConAIObject *object, std::uint32_t value) {
    object->field78 = reinterpret_cast<void *>(static_cast<std::uintptr_t>(value));
    Record("set-conai-field78", PointerText(object) + "|" + std::to_string(value));
}

void SetConAIObjectField7C_005FC300(aoe2::pc::ConAIObject *object, std::uint32_t value) {
    object->field7C = reinterpret_cast<void *>(static_cast<std::uintptr_t>(value));
    Record("set-conai-field7c", PointerText(object) + "|" + std::to_string(value));
}

void CallConAIObjectMethod_004392D0(aoe2::pc::ConAIObject *object, std::uint32_t value) {
    Record("call-conai-method-004392d0", PointerText(object) + "|" + std::to_string(value));
}

void CallConAIObjectMethod_005CA680(aoe2::pc::ConAIObject *object, std::uint32_t value) {
    Record("call-conai-method-005ca680", PointerText(object) + "|" + std::to_string(value));
}

void CallConAIObjectMethod_005FD870(aoe2::pc::ConAIObject *object, std::uint32_t value) {
    Record("call-conai-method-005fd870", PointerText(object) + "|" + std::to_string(value));
}

void *AllocateMemory_006137B0(std::uint32_t size) {
    Check(size == 0x80, "0x005FAEC0 allocates each list item with a size of 0x80 bytes");
    allocatedConAIObjects.emplace_back();
    Record("allocate", std::to_string(size));
    return &allocatedConAIObjects.back();
}

void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count) {
    if (destination != nullptr && guardedReadPosition + count <= guardedReadBytes.size()) {
        std::memcpy(destination, guardedReadBytes.data() + guardedReadPosition, count);
        guardedReadPosition += count;
    }

    Record("read-guarded", std::to_string(streamDescriptor) + "|" + PointerText(destination) + "|" + std::to_string(count));
}

char *CopyBoundedText_00614D60(char *destination, const char *source, std::uint32_t count) {
    Record("copy-base", std::string(source) + "|" + PointerText(destination) + "|" + std::to_string(count));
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
    VerifyLayoutContracts();

    aoe2::pc::AIObjectIdentity object{};
    SeedIdentity(object);
    Check(object.GetOwnerId005F62A0() == kOwnerId, "0x005F62A0 returns the owner identifier at +0x4C");
    Check(object.GetField98_005F6300() == 0xABCD1234, "0x005F6300 returns the positional field at +0x98");

    ResetHistoryDependencies();
    aoe2::pc::AIObjectEmbedded embedded{};
    std::fill(reinterpret_cast<char *>(&embedded), reinterpret_cast<char *>(&embedded) + sizeof(embedded), '#');
    embedded.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::AIObjectEmbedded *embeddedResult = embedded.Construct005F6100("Tactical AI", kTacticalModuleTypeId);
    Check(embeddedResult == &embedded, "0x005F6100 returns the embedded object");
    Check(embedded.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6100 installs the embedded vtable");
    Check(embedded.moduleTypeId == kTacticalModuleTypeId, "0x005F6100 stores the module-type value at embedded +0x04");
    CheckPrefix(embedded.name, "Tactical AI", 0x3F, "0x005F6100 copies and zero-pads 0x3F embedded-name bytes");
    Check(embedded.name[0x3F] == '#', "0x005F6100 leaves the final embedded-name byte at +0x4B unchanged");
    CheckEvent(0, "copy-base", std::string("Tactical AI|") + PointerText(embedded.name) + "|63");

    ResetHistoryDependencies();
    std::fill(reinterpret_cast<char *>(&embedded), reinterpret_cast<char *>(&embedded) + sizeof(embedded), '#');
    embeddedResult = embedded.Construct005F6100(nullptr, kTradeModuleTypeId);
    Check(embeddedResult == &embedded, "0x005F6100 returns the embedded object for a null name");
    Check(embedded.moduleTypeId == kTradeModuleTypeId, "0x005F6100 stores the module type before testing the name");
    Check(embedded.name[0] == '\0', "0x005F6100 writes one terminator for a null name");
    Check(std::all_of(embedded.name + 1, embedded.name + sizeof(embedded.name), [](char value) { return value == '#'; }),
          "0x005F6100 leaves the rest of the embedded-name buffer unchanged for a null name");
    Check(events.empty(), "0x005F6100 does not call the bounded copier for a null name");

    ResetHistoryDependencies();
    std::fill(reinterpret_cast<char *>(&object), reinterpret_cast<char *>(&object) + sizeof(object), '#');
    aoe2::pc::AIObjectIdentity *outerResult = object.Construct005F61B0(kBaseName, kMainDecisionModuleTypeId, kOwnerId, kIgnoredConstructorArgument);
    Check(outerResult == &object, "0x005F61B0 returns the outer object");
    Check(object.vtablePointer == kOuterAIObjectVtable, "0x005F61B0 installs the outer vtable");
    Check(object.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F61B0 constructs the embedded object at +0x04");
    Check(object.baseObject.moduleTypeId == kMainDecisionModuleTypeId, "0x005F61B0 stores the module-type value through the embedded constructor");
    CheckPrefix(object.baseObject.name, kBaseName, 0x3F, "0x005F61B0 copies and zero-pads the embedded name through 0x005F6100");
    Check(object.baseObject.name[0x3F] == '#', "0x005F61B0 leaves the final embedded-name byte unchanged");
    Check(object.ownerId == kOwnerId, "0x005F61B0 stores the third argument at +0x4C");
    Check(std::memcmp(object.ownerName, "Unknown", sizeof("Unknown")) == 0, "0x005F61B0 copies the retail Unknown string into +0x50");
    Check(std::all_of(object.ownerName + sizeof("Unknown"), object.ownerName + sizeof(object.ownerName), [](char value) { return value == '#'; }),
          "0x005F61B0 leaves the remainder of the 0x40-byte owner-name region unchanged");
    Check(object.field90 == 0, "0x005F61B0 clears +0x90");
    Check(object.field94 == 0, "0x005F61B0 clears +0x94");
    Check(object.field98 == 0, "0x005F61B0 clears +0x98");
    Check(object.historyLoggingEnabled == 0, "0x005F61B0 clears +0x9C");
    Check(object.fieldA0 == 0, "0x005F61B0 clears +0xA0");
    Check(object.fieldA4 == 0, "0x005F61B0 clears the separate byte at +0xA4");
    Check(object.reserved00A5[0] == '#' && object.reserved00A5[sizeof(object.reserved00A5) - 1] == '#',
          "0x005F61B0 preserves the reserved region from +0xA5 through +0xE3");
    Check(object.fieldE4 == 5, "0x005F61B0 stores 5 at +0xE4");
    Check(object.fieldE8 == 0x32, "0x005F61B0 stores 0x32 at +0xE8");
    Check(object.fieldEC == 0, "0x005F61B0 clears +0xEC");
    CheckEvent(0, "copy-base", std::string(kBaseName) + "|" + PointerText(object.baseObject.name) + "|63");

    ResetHistoryDependencies();
    aoe2::pc::ResourceAIComponent resource{};
    std::fill(reinterpret_cast<char *>(&resource), reinterpret_cast<char *>(&resource) + sizeof(resource), '#');
    resource.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::ResourceAIComponent *resourceResult =
        resource.Construct0048A030(kResourceAIOwnerId, kResourceAIFieldF4Value, kResourceAIUnreadArgument00C, kResourceAIUnreadArgument010,
                                   kResourceAIUnreadArgument014, kResourceAIUnreadArgument018);
    Check(resourceResult == &resource, "0x0048A030 returns the Resource AI component");
    Check(resource.vtablePointer == kResourceAIObjectVtable, "0x0048A030 installs the Resource AI vtable");
    Check(resource.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x0048A030 constructs the embedded object through the identity constructor");
    Check(resource.baseObject.moduleTypeId == kResourceAIModuleTypeId, "0x0048A030 supplies the Resource AI module-type value 0x3EF");
    CheckPrefix(resource.baseObject.name, kResourceAIName, 0x3F, "0x0048A030 copies and zero-pads the retail Resource AI name");
    Check(resource.baseObject.name[0x3F] == '#', "0x0048A030 leaves the final Resource AI name byte unchanged");
    Check(resource.ownerId == kResourceAIOwnerId, "0x0048A030 stores its first argument as the owner identifier");
    Check(resource.fieldF0 == nullptr, "0x0048A030 clears the field at +0xF0");
    Check(resource.fieldF4 == kResourceAIFieldF4Value, "0x0048A030 stores its second argument at +0xF4");
    Check(std::memcmp(resource.ownerName, "Unknown", sizeof("Unknown")) == 0,
          "0x0048A030 copies the retail Unknown owner name through the identity constructor");
    Check(resource.field90 == 0 && resource.field94 == 0, "0x0048A030 clears the identity fields at +0x90 and +0x94");
    Check(resource.field98 == 0 && resource.historyLoggingEnabled == 0, "0x0048A030 clears the identity fields at +0x98 and +0x9C");
    Check(resource.fieldA0 == 0 && resource.fieldA4 == 0, "0x0048A030 clears the identity fields at +0xA0 and +0xA4");
    Check(resource.fieldE4 == 5 && resource.fieldE8 == 0x32 && resource.fieldEC == 0,
          "0x0048A030 initializes the identity construction fields at +0xE4 through +0xEC");
    CheckEvent(0, "copy-base", std::string(kResourceAIName) + "|" + PointerText(resource.baseObject.name) + "|63");
    Check(events.size() == 1, "0x0048A030 does not call the guarded transfer helper");

    ResetHistoryDependencies();
    std::fill(reinterpret_cast<char *>(&resource), reinterpret_cast<char *>(&resource) + sizeof(resource), '#');
    resource.vtablePointer = kCorruptAIObjectVtable;
    guardedReadBytes = {kResourceAITransferredValueF4, 0, 0, 0};
    aoe2::pc::ResourceAIComponent *alternateResourceResult = resource.Construct0048A090(kResourceAIAlternateOwnerId, kResourceAIStreamDescriptor);
    Check(alternateResourceResult == &resource, "0x0048A090 returns the Resource AI component");
    Check(resource.vtablePointer == kResourceAIObjectVtable, "0x0048A090 installs the Resource AI vtable");
    Check(resource.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x0048A090 constructs the embedded object through the identity constructor");
    Check(resource.baseObject.moduleTypeId == kResourceAIModuleTypeId, "0x0048A090 supplies the Resource AI module-type value 0x3EF");
    CheckPrefix(resource.baseObject.name, kAbbreviatedResourceAIName, 0x3F, "0x0048A090 copies and zero-pads the retail ResAI name");
    Check(resource.ownerId == kResourceAIAlternateOwnerId, "0x0048A090 stores its first argument as the owner identifier");
    Check(resource.fieldF0 == nullptr, "0x0048A090 clears the field at +0xF0");
    Check(resource.fieldF4 == kResourceAITransferredValueF4, "0x0048A090 stores four source bytes at +0xF4");
    CheckEvent(0, "copy-base", std::string(kAbbreviatedResourceAIName) + "|" + PointerText(resource.baseObject.name) + "|63");
    CheckEvent(1, "read-guarded", std::to_string(kResourceAIStreamDescriptor) + "|" + PointerText(&resource.fieldF4) + "|4");
    Check(events.size() == 2, "0x0048A090 calls the guarded read helper exactly once");

    ResetHistoryDependencies();
    SeedIdentity(resource);
    resource.vtablePointer = kCorruptAIObjectVtable;
    resource.baseObject.vtablePointer = kCorruptAIObjectVtable;
    resource.fieldF0 = &resource;
    resource.fieldF4 = 0x33;
    resource.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    resource.ScalarDestroy0048A110();
    Check(resource.vtablePointer == kOuterAIObjectVtable,
          "0x0048A110 tail-jumps to the identity scalar destructor and restores the outer identity vtable");
    Check(resource.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x0048A110 restores the embedded vtable after closing the shared history stream");
    Check(resource.fieldF0 == &resource, "0x0048A110 preserves the field at +0xF0");
    Check(resource.fieldF4 == 0x33, "0x0048A110 preserves the field at +0xF4");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x0048A110 clears the shared history stream");
    Check(resource.fieldA0 == 0, "0x0048A110 clears the identity field at +0xA0");
    Check(freedPointers.empty(), "0x0048A110 performs no deallocation");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}},
          "0x0048A110 closes the shared history stream through the identity scalar destructor");

    ResetHistoryDependencies();
    SeedIdentity(resource);
    resource.vtablePointer = kCorruptAIObjectVtable;
    resource.baseObject.vtablePointer = kCorruptAIObjectVtable;
    resource.fieldF0 = &resource;
    resource.fieldF4 = 0x44;
    resource.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::ResourceAIComponent *resourceFlagsZeroResult = resource.DeletingDestroy0048A070(0);
    Check(resourceFlagsZeroResult == &resource, "0x0048A070 returns the Resource AI component with flags zero");
    Check(resource.vtablePointer == kOuterAIObjectVtable, "0x0048A070 ends with the restored identity outer vtable");
    Check(resource.fieldF0 == &resource, "0x0048A070 preserves +0xF0 through the scalar destructor");
    Check(resource.fieldF4 == 0x44, "0x0048A070 preserves +0xF4 through the scalar destructor");
    Check(freedPointers.empty(), "0x0048A070 does not free the Resource AI component with flags zero");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "0x0048A070 closes the stream without freeing with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(resource);
    resource.vtablePointer = kCorruptAIObjectVtable;
    resource.baseObject.vtablePointer = kCorruptAIObjectVtable;
    resource.fieldF0 = &resource;
    resource.fieldF4 = 0x55;
    resource.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::ResourceAIComponent *resourceFlagsOneResult = resource.DeletingDestroy0048A070(1);
    Check(resourceFlagsOneResult == &resource, "0x0048A070 returns the Resource AI component with flags one");
    Check(resource.vtablePointer == kOuterAIObjectVtable, "0x0048A070 restores the identity outer vtable before freeing");
    Check(resource.fieldF0 == &resource, "0x0048A070 preserves +0xF0 before freeing");
    Check(resource.fieldF4 == 0x55, "0x0048A070 preserves +0xF4 before freeing");
    Check(freedPointers.size() == 1, "0x0048A070 frees only the Resource AI component when bit zero is set");
    Check(freedPointers.at(0) == &resource, "0x0048A070 passes the Resource AI component to free memory");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"close", "stream"},
                  {"free", PointerText(&resource)},
              },
          "0x0048A070 closes the stream before freeing the Resource AI component");

    ResetHistoryDependencies();
    aoe2::pc::EmotionalAIComponent emotional{};
    std::fill(reinterpret_cast<char *>(&emotional), reinterpret_cast<char *>(&emotional) + sizeof(emotional), '#');
    emotional.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::EmotionalAIComponent *emotionalResult = emotional.Construct005F9FB0(kEmotionalAIOwnerId, kEmotionalAIArgument008);
    Check(emotionalResult == &emotional, "0x005F9FB0 returns the Emotional AI component");
    Check(emotional.vtablePointer == kEmotionalAIObjectVtable, "0x005F9FB0 installs the Emotional AI vtable");
    Check(emotional.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005F9FB0 constructs the embedded object through the identity constructor");
    Check(emotional.baseObject.moduleTypeId == kEmotionalAIModuleTypeId, "0x005F9FB0 supplies the Emotional AI module-type value 0x3EC");
    CheckPrefix(emotional.baseObject.name, kEmotionalAIName, 0x3F, "0x005F9FB0 copies and zero-pads the retail Emotional AI name");
    Check(emotional.ownerId == kEmotionalAIOwnerId, "0x005F9FB0 stores its first argument as the owner identifier");
    Check(emotional.fieldF0 == nullptr, "0x005F9FB0 clears the field at +0xF0");
    Check(std::all_of(emotional.fieldF4, emotional.fieldF4 + sizeof(emotional.fieldF4) / sizeof(emotional.fieldF4[0]),
                      [](std::uint32_t value) { return value == kEmotionalAIDefaultFieldF4; }),
          "0x005F9FB0 initializes all six +0xF4-series fields to 0x31");
    CheckEmotionalStanceStrings(emotional);
    Check(std::memcmp(emotional.ownerName, "Unknown", sizeof("Unknown")) == 0,
          "0x005F9FB0 copies the retail Unknown owner name through the identity constructor");
    Check(emotional.field90 == 0 && emotional.field94 == 0, "0x005F9FB0 clears the identity fields at +0x90 and +0x94");
    Check(emotional.field98 == 0 && emotional.historyLoggingEnabled == 0, "0x005F9FB0 clears the identity fields at +0x98 and +0x9C");
    Check(emotional.fieldA0 == 0 && emotional.fieldA4 == 0, "0x005F9FB0 clears the identity fields at +0xA0 and +0xA4");
    Check(emotional.fieldE4 == 5 && emotional.fieldE8 == 0x32 && emotional.fieldEC == 0,
          "0x005F9FB0 initializes the identity construction fields at +0xE4 through +0xEC");
    CheckEvent(0, "copy-base", std::string(kEmotionalAIName) + "|" + PointerText(emotional.baseObject.name) + "|63");
    Check(events.size() == 1, "0x005F9FB0 does not call the guarded transfer helper");

    ResetHistoryDependencies();
    std::fill(reinterpret_cast<char *>(&emotional), reinterpret_cast<char *>(&emotional) + sizeof(emotional), '#');
    emotional.vtablePointer = kCorruptAIObjectVtable;
    guardedReadBytes.resize(sizeof(kEmotionalAITransferredFieldF4Values));
    std::memcpy(guardedReadBytes.data(), kEmotionalAITransferredFieldF4Values, sizeof(kEmotionalAITransferredFieldF4Values));
    aoe2::pc::EmotionalAIComponent *alternateEmotionalResult =
        emotional.Construct005FA110(kEmotionalAIAlternateOwnerId, kEmotionalAIStreamDescriptor);
    Check(alternateEmotionalResult == &emotional, "0x005FA110 returns the Emotional AI component");
    Check(emotional.vtablePointer == kEmotionalAIObjectVtable, "0x005FA110 installs the Emotional AI vtable");
    Check(emotional.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005FA110 constructs the embedded object through the identity constructor");
    Check(emotional.baseObject.moduleTypeId == kEmotionalAIModuleTypeId, "0x005FA110 supplies the Emotional AI module-type value 0x3EC");
    CheckPrefix(emotional.baseObject.name, kEmotionalAIName, 0x3F, "0x005FA110 copies and zero-pads the retail Emotional AI name");
    Check(emotional.ownerId == kEmotionalAIAlternateOwnerId, "0x005FA110 stores its first argument as the owner identifier");
    Check(emotional.fieldF0 == nullptr, "0x005FA110 clears the field at +0xF0");
    for (std::size_t index = 0; index < 6; ++index) {
        Check(emotional.fieldF4[index] == kEmotionalAITransferredFieldF4Values[index],
              "0x005FA110 reads sequential four-byte values into the six +0xF4-series fields");
    }
    CheckEmotionalStanceStrings(emotional);
    CheckEvent(0, "copy-base", std::string(kEmotionalAIName) + "|" + PointerText(emotional.baseObject.name) + "|63");
    for (std::size_t index = 0; index < 6; ++index) {
        CheckEvent(index + 1, "read-guarded", std::to_string(kEmotionalAIStreamDescriptor) + "|" + PointerText(&emotional.fieldF4[index]) + "|4");
    }
    Check(events.size() == 7, "0x005FA110 calls the guarded read helper exactly six times with one descriptor");

    ResetHistoryDependencies();
    SeedIdentity(emotional);
    emotional.vtablePointer = kCorruptAIObjectVtable;
    emotional.baseObject.vtablePointer = kCorruptAIObjectVtable;
    emotional.fieldF0 = &emotional;
    std::fill(emotional.fieldF4, emotional.fieldF4 + 6, 0x77);
    emotional.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    emotional.ScalarDestroy005FA280();
    Check(emotional.vtablePointer == kOuterAIObjectVtable,
          "0x005FA280 tail-jumps to the identity scalar destructor and restores the outer identity vtable");
    Check(emotional.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005FA280 restores the embedded vtable after closing the shared history stream");
    Check(emotional.fieldF0 == nullptr, "0x005FA280 clears the field at +0xF0");
    Check(std::all_of(emotional.fieldF4, emotional.fieldF4 + 6, [](std::uint32_t value) { return value == 0x77; }),
          "0x005FA280 preserves all six +0xF4-series fields");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x005FA280 clears the shared history stream");
    Check(emotional.fieldA0 == 0, "0x005FA280 clears the identity field at +0xA0");
    Check(freedPointers.empty(), "0x005FA280 performs no deallocation");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}},
          "0x005FA280 closes the shared history stream through the identity scalar destructor");

    ResetHistoryDependencies();
    SeedIdentity(emotional);
    emotional.vtablePointer = kCorruptAIObjectVtable;
    emotional.baseObject.vtablePointer = kCorruptAIObjectVtable;
    emotional.fieldF0 = &emotional;
    std::fill(emotional.fieldF4, emotional.fieldF4 + 6, 0x88);
    emotional.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::EmotionalAIComponent *emotionalFlagsZeroResult = emotional.DeletingDestroy005FA0F0(0);
    Check(emotionalFlagsZeroResult == &emotional, "0x005FA0F0 returns the Emotional AI component with flags zero");
    Check(emotional.vtablePointer == kOuterAIObjectVtable, "0x005FA0F0 ends with the restored identity outer vtable");
    Check(emotional.fieldF0 == nullptr, "0x005FA0F0 clears +0xF0 through the scalar destructor");
    Check(std::all_of(emotional.fieldF4, emotional.fieldF4 + 6, [](std::uint32_t value) { return value == 0x88; }),
          "0x005FA0F0 preserves all six +0xF4-series fields");
    Check(freedPointers.empty(), "0x005FA0F0 does not free the Emotional AI component with flags zero");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "0x005FA0F0 closes the stream without freeing with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(emotional);
    emotional.vtablePointer = kCorruptAIObjectVtable;
    emotional.baseObject.vtablePointer = kCorruptAIObjectVtable;
    emotional.fieldF0 = &emotional;
    std::fill(emotional.fieldF4, emotional.fieldF4 + 6, 0x99);
    emotional.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::EmotionalAIComponent *emotionalFlagsOneResult = emotional.DeletingDestroy005FA0F0(1);
    Check(emotionalFlagsOneResult == &emotional, "0x005FA0F0 returns the Emotional AI component with flags one");
    Check(emotional.vtablePointer == kOuterAIObjectVtable, "0x005FA0F0 restores the identity outer vtable before freeing");
    Check(emotional.fieldF0 == nullptr, "0x005FA0F0 clears +0xF0 before freeing");
    Check(std::all_of(emotional.fieldF4, emotional.fieldF4 + 6, [](std::uint32_t value) { return value == 0x99; }),
          "0x005FA0F0 preserves all six +0xF4-series fields before freeing");
    Check(freedPointers.size() == 1, "0x005FA0F0 frees only the Emotional AI component when bit zero is set");
    Check(freedPointers.at(0) == &emotional, "0x005FA0F0 passes the Emotional AI component to free memory");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"close", "stream"},
                  {"free", PointerText(&emotional)},
              },
          "0x005FA0F0 closes the stream before freeing the Emotional AI component");

    ResetHistoryDependencies();
    aoe2::pc::ConAIComponent conai{};
    std::fill(reinterpret_cast<char *>(&conai), reinterpret_cast<char *>(&conai) + sizeof(conai), '#');
    conai.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::ConAIComponent *conAIResult = conai.Construct005FADA0(kConAIOwnerId, kConAIArgument008);
    Check(conAIResult == &conai, "0x005FADA0 returns the ConAI component");
    Check(conai.vtablePointer == kConAIObjectVtable, "0x005FADA0 installs the ConAI vtable");
    Check(conai.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005FADA0 constructs the embedded object through the identity constructor");
    Check(conai.baseObject.moduleTypeId == kConAIModuleTypeId, "0x005FADA0 supplies the ConAI module-type value 0x3EA");
    CheckPrefix(conai.baseObject.name, kConAIName, 0x3F, "0x005FADA0 copies and zero-pads the retail ConAI name");
    Check(conai.ownerId == kConAIOwnerId, "0x005FADA0 stores its first argument as the owner identifier");
    Check(conai.fieldF0 == 0, "0x005FADA0 clears the field at +0xF0");
    Check(conai.field174 == 0, "0x005FADA0 clears the field at +0x174");
    Check(conai.fieldF4.vtablePointer == kConAIInlineObjectVtable, "0x005FADA0 constructs the first inline object through helper 0x005FC160");
    Check(conai.fieldF4.field6C == &conai.fieldF4, "0x005FADA0 restores the first object's field at +0x6C");
    Check(conai.fieldF4.field70 == &conai.fieldF4, "0x005FADA0 restores the first object's field at +0x70");
    Check(conai.field178.vtablePointer == kConAIInlineObjectVtable, "0x005FADA0 constructs the second inline object through helper 0x005FC160");
    Check(conai.field178.field6C == &conai.field178, "0x005FADA0 restores the second object's field at +0x6C");
    Check(conai.field178.field70 == &conai.field178, "0x005FADA0 restores the second object's field at +0x70");
    Check(conai.fieldF4.field74 == reinterpret_cast<void *>(0) && conai.fieldF4.field78 == reinterpret_cast<void *>(0) &&
              conai.fieldF4.field7C == reinterpret_cast<void *>(0),
          "0x005FADA0 clears the first object's linked-list fields at +0x74 through +0x7C");
    Check(conai.field178.field74 == reinterpret_cast<void *>(0) && conai.field178.field78 == reinterpret_cast<void *>(0) &&
              conai.field178.field7C == reinterpret_cast<void *>(0),
          "0x005FADA0 clears the second object's linked-list fields at +0x74 through +0x7C");
    Check(conai.field1F8[0] == '\0', "0x005FADA0 writes one terminator to the field at +0x1F8");
    Check(std::all_of(conai.field1F8 + 1, conai.field1F8 + sizeof(conai.field1F8), [](char value) { return value == '#'; }),
          "0x005FADA0 leaves the remainder of the 0x104-byte field at +0x1F8 unchanged");
    Check(conai.field2FC == -1.0f && conai.field300 == -1.0f && conai.field304 == -1.0f, "0x005FADA0 stores -1.0f at +0x2FC, +0x300, and +0x304");
    Check(conai.field308 == 0xFFFFFFFFu && conai.field30C == 0xFFFFFFFFu && conai.field310 == 0,
          "0x005FADA0 stores -1 at +0x308 and +0x30C and zero at +0x310");
    Check(std::memcmp(conai.ownerName, "Unknown", sizeof("Unknown")) == 0,
          "0x005FADA0 copies the retail Unknown owner name through the identity constructor");
    Check(conai.field90 == 0 && conai.field94 == 0, "0x005FADA0 clears the identity fields at +0x90 and +0x94");
    Check(conai.field98 == 0 && conai.historyLoggingEnabled == 0, "0x005FADA0 clears the identity fields at +0x98 and +0x9C");
    Check(conai.fieldA0 == 0 && conai.fieldA4 == 0, "0x005FADA0 clears the identity fields at +0xA0 and +0xA4");
    Check(conai.fieldE4 == 5 && conai.fieldE8 == 0x32 && conai.fieldEC == 0,
          "0x005FADA0 initializes the identity construction fields at +0xE4 through +0xEC");
    CheckEvent(0, "copy-base", std::string(kConAIName) + "|" + PointerText(conai.baseObject.name) + "|63");
    CheckEvent(1, "construct-conai-object", PointerText(&conai.fieldF4));
    CheckEvent(2, "construct-conai-object", PointerText(&conai.field178));
    Check(events.size() == 3, "0x005FADA0 constructs both inline ConAI objects exactly once");

    ResetHistoryDependencies();
    allocatedConAIObjects.clear();
    allocatedConAIObjects.reserve(4);
    SeedAlternateConAIReads();
    aoe2::pc::ConAIComponent alternateConAI{};
    std::fill(reinterpret_cast<char *>(&alternateConAI), reinterpret_cast<char *>(&alternateConAI) + sizeof(alternateConAI), '#');
    alternateConAI.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::ConAIComponent *alternateConAIResult = alternateConAI.Construct005FAEC0(kConAIAlternateOwnerId, kConAIStreamDescriptor);
    Check(alternateConAIResult == &alternateConAI, "0x005FAEC0 returns the ConAI component");
    Check(alternateConAI.vtablePointer == kConAIObjectVtable, "0x005FAEC0 installs the ConAI vtable");
    Check(alternateConAI.ownerId == kConAIAlternateOwnerId, "0x005FAEC0 stores its first argument as the owner identifier");
    Check(alternateConAI.fieldF0 == 2, "0x005FAEC0 reads the first list count at +0xF0");
    Check(alternateConAI.field174 == 1, "0x005FAEC0 reads the second list count at +0x174");
    CheckPrefix(alternateConAI.field1F8, "North", kConAIPlanNameLength, "0x005FAEC0 reads the +0x1F8 text and writes its terminator");
    Check(alternateConAI.field2FC == -1.5f && alternateConAI.field300 == -2.5f && alternateConAI.field304 == -3.5f,
          "0x005FAEC0 reads the three float fields at +0x2FC through +0x304");
    Check(alternateConAI.field308 == kConAIField308 && alternateConAI.field30C == kConAIField30C && alternateConAI.field310 == 0,
          "0x005FAEC0 reads +0x308 and +0x30C and preserves the constructed zero at +0x310");
    Check(CountEvents("read-guarded") == 54, "0x005FAEC0 consumes 54 guarded reads for two first-list items and one second-list item");
    Check(CountEvents("allocate") == 3, "0x005FAEC0 allocates three 0x80-byte list items");
    Check(CountEvents("construct-conai-item") == 3, "0x005FAEC0 constructs three serialized list items");
    Check(CountEvents("set-conai-field74") == 3, "0x005FAEC0 stores one +0x74 value per serialized item");
    Check(CountEvents("set-conai-field78") == 3, "0x005FAEC0 stores one +0x78 value per serialized item");
    Check(CountEvents("set-conai-field7c") == 3, "0x005FAEC0 stores one +0x7C value per serialized item");
    Check(CountEvents("call-conai-method-004392d0") == 3, "0x005FAEC0 calls 0x004392D0 once per serialized item");
    Check(CountEvents("call-conai-method-005ca680") == 3, "0x005FAEC0 calls 0x005CA680 once per serialized item");
    Check(CountEvents("call-conai-method-005fd870") == 3, "0x005FAEC0 calls 0x005FD870 once per serialized item");

    aoe2::pc::ConAIObject *firstItem = &allocatedConAIObjects[0];
    aoe2::pc::ConAIObject *secondItem = &allocatedConAIObjects[1];
    aoe2::pc::ConAIObject *thirdItem = &allocatedConAIObjects[2];
    Check(firstItem->field70 == &alternateConAI.fieldF4 && secondItem->field70 == firstItem && secondItem->field6C == &alternateConAI.fieldF4 &&
              firstItem->field6C == secondItem && alternateConAI.fieldF4.field6C == firstItem && alternateConAI.fieldF4.field70 == secondItem,
          "0x005FAEC0 appends the first list so +0x70 walks newest-to-oldest and +0x6C walks oldest-to-newest");
    Check(thirdItem->field70 == &alternateConAI.field178 && thirdItem->field6C == &alternateConAI.field178 &&
              alternateConAI.field178.field6C == thirdItem && alternateConAI.field178.field70 == thirdItem,
          "0x005FAEC0 appends the second list with the same sentinel and node orientation");

    constexpr std::size_t firstWrapperIndexes[7] = {3, 4, 5, 6, 7, 8, 0};
    constexpr std::size_t secondWrapperIndexes[7] = {3, 4, 5, 6, 7, 8, 0};
    auto expectedListOneEvent = [&](aoe2::pc::ConAIObject *object, std::uint32_t increment) {
        return SerializedConAIEventText(
            object, kConAIListOneValues[firstWrapperIndexes[0]] + increment, kConAIListOneValues[firstWrapperIndexes[1]] + increment,
            kConAIListOneValues[firstWrapperIndexes[2]] + increment, kConAIListOneValues[firstWrapperIndexes[3]] + increment,
            kConAIListOneValues[firstWrapperIndexes[4]] + increment, kConAIListOneValues[firstWrapperIndexes[5]] + increment,
            kConAIListOneValues[firstWrapperIndexes[6]] + increment, increment == 0 ? "Alpha" : "Beta");
    };
    auto expectedListTwoEvent = [&]() {
        return SerializedConAIEventText(thirdItem, kConAIListTwoValues[secondWrapperIndexes[0]], kConAIListTwoValues[secondWrapperIndexes[1]],
                                        kConAIListTwoValues[secondWrapperIndexes[2]], kConAIListTwoValues[secondWrapperIndexes[3]],
                                        kConAIListTwoValues[secondWrapperIndexes[4]], kConAIListTwoValues[secondWrapperIndexes[5]],
                                        kConAIListTwoValues[secondWrapperIndexes[6]], "Gamma");
    };
    auto nthSerializedEvent = [&](std::size_t index, const std::string &text) {
        auto event = events.begin();
        for (std::size_t seen = 0; event != events.end(); ++event) {
            if (event->kind == "construct-conai-item" && seen++ == index) {
                break;
            }
        }
        Check(event != events.end(), "0x005FAEC0 records all three serialized constructions");
        Check(event->text == text, "0x005FAEC0 preserves the exact serialized constructor argument order");
    };
    nthSerializedEvent(0, expectedListOneEvent(firstItem, 0));
    nthSerializedEvent(1, expectedListOneEvent(secondItem, 0x100));
    nthSerializedEvent(2, expectedListTwoEvent());
    Check(std::any_of(events.begin(), events.end(),
                      [&](const DependencyEvent &event) {
                          return event.kind == "set-conai-field74" &&
                                 event.text == PointerText(firstItem) + "|" + std::to_string(kConAIListOneValues[10]);
                      }),
          "0x005FAEC0 passes the first list's eleventh serialized value to setter 0x005FC2B0");

    ResetHistoryDependencies();
    SeedIdentity(conai);
    conai.vtablePointer = kCorruptAIObjectVtable;
    conai.baseObject.vtablePointer = kCorruptAIObjectVtable;
    conai.fieldF0 = 3;
    conai.field174 = 2;
    conai.fieldF4.field6C = &conai;
    conai.fieldF4.field70 = &conai.fieldF4;
    conai.field178.field6C = &conai.field178;
    conai.field178.field70 = &conai;
    conai.field1F8[0] = 'C';
    conai.field1F8[0x103] = 'N';
    conai.field2FC = -2.0f;
    conai.field300 = -3.0f;
    conai.field304 = -4.0f;
    conai.field308 = 0x12345678;
    conai.field30C = 0x9ABCDEF0;
    conai.field310 = 0xCAFEBABE;
    conai.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    conai.ScalarDestroy005FB3D0();
    Check(conai.vtablePointer == kOuterAIObjectVtable,
          "0x005FB3D0 tail-jumps to the identity scalar destructor and restores the outer identity vtable");
    Check(conai.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005FB3D0 restores the embedded vtable after closing the shared history stream");
    Check(conai.fieldF0 == 0, "0x005FB3D0 clears the first list count at +0xF0");
    Check(conai.field174 == 0, "0x005FB3D0 clears the second list count at +0x174");
    Check(conai.fieldF4.field6C == &conai.fieldF4 && conai.fieldF4.field70 == &conai.fieldF4,
          "0x005FB3D0 resets the first object's fields at +0x6C and +0x70");
    Check(conai.field178.field6C == &conai.field178 && conai.field178.field70 == &conai.field178,
          "0x005FB3D0 resets the second object's fields at +0x6C and +0x70");
    Check(conai.field1F8[0] == 'C' && conai.field1F8[0x103] == 'N', "0x005FB3D0 preserves the field at +0x1F8");
    Check(conai.field2FC == -2.0f && conai.field300 == -3.0f && conai.field304 == -4.0f,
          "0x005FB3D0 preserves the float fields at +0x2FC through +0x304");
    Check(conai.field308 == 0x12345678 && conai.field30C == 0x9ABCDEF0 && conai.field310 == 0xCAFEBABE,
          "0x005FB3D0 preserves the fields at +0x308 through +0x310");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x005FB3D0 clears the shared history stream");
    Check(conai.fieldA0 == 0, "0x005FB3D0 clears the identity field at +0xA0");
    Check(freedPointers.empty(), "0x005FB3D0 performs no deallocation");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"destroy-conai-first-list", PointerText(&conai)},
                  {"destroy-conai-second-list", PointerText(&conai)},
                  {"close", "stream"},
              },
          "0x005FB3D0 destroys both inline lists before closing the shared history stream");

    ResetHistoryDependencies();
    SeedIdentity(conai);
    conai.vtablePointer = kCorruptAIObjectVtable;
    conai.baseObject.vtablePointer = kCorruptAIObjectVtable;
    conai.fieldF0 = 0;
    conai.field174 = 2;
    conai.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::ConAIComponent *conAIFlagsZeroResult = conai.DeletingDestroy005FAEA0(0);
    Check(conAIFlagsZeroResult == &conai, "0x005FAEA0 returns the ConAI component with flags zero");
    Check(conai.vtablePointer == kOuterAIObjectVtable, "0x005FAEA0 ends with the restored identity outer vtable");
    Check(freedPointers.empty(), "0x005FAEA0 does not free the ConAI component with flags zero");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"destroy-conai-second-list", PointerText(&conai)},
                  {"close", "stream"},
              },
          "0x005FAEA0 skips the first list when +0xF0 is zero and still destroys the second list");

    ResetHistoryDependencies();
    SeedIdentity(conai);
    conai.vtablePointer = kCorruptAIObjectVtable;
    conai.baseObject.vtablePointer = kCorruptAIObjectVtable;
    conai.fieldF0 = 3;
    conai.field174 = 2;
    conai.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::ConAIComponent *conAIFlagsOneResult = conai.DeletingDestroy005FAEA0(1);
    Check(conAIFlagsOneResult == &conai, "0x005FAEA0 returns the ConAI component with flags one");
    Check(conai.vtablePointer == kOuterAIObjectVtable, "0x005FAEA0 restores the identity outer vtable before freeing");
    Check(freedPointers.size() == 1, "0x005FAEA0 frees only the ConAI component when bit zero is set");
    Check(freedPointers.at(0) == &conai, "0x005FAEA0 passes the ConAI component to free memory");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"destroy-conai-first-list", PointerText(&conai)},
                  {"destroy-conai-second-list", PointerText(&conai)},
                  {"close", "stream"},
                  {"free", PointerText(&conai)},
              },
          "0x005FAEA0 destroys both inline lists before closing the stream and freeing the component");

    ResetHistoryDependencies();
    aoe2::pc::DiplomacyAIComponent diplomacy{};
    std::fill(reinterpret_cast<char *>(&diplomacy), reinterpret_cast<char *>(&diplomacy) + sizeof(diplomacy), '#');
    diplomacy.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::DiplomacyAIComponent *diplomacyResult = diplomacy.Construct005FA470(kDiplomacyAIOwnerId, kDiplomacyAIArgument008);
    Check(diplomacyResult == &diplomacy, "0x005FA470 returns the Diplomacy AI component");
    Check(diplomacy.vtablePointer == kDiplomacyAIObjectVtable, "0x005FA470 installs the Diplomacy AI vtable");
    Check(diplomacy.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005FA470 constructs the embedded object through the identity constructor");
    Check(diplomacy.baseObject.moduleTypeId == kDiplomacyAIModuleTypeId, "0x005FA470 supplies the Diplomacy AI module-type value 0x3EB");
    CheckPrefix(diplomacy.baseObject.name, kDiplomacyAIName, 0x3F, "0x005FA470 copies and zero-pads the retail Diplomacy AI name");
    Check(diplomacy.ownerId == kDiplomacyAIOwnerId, "0x005FA470 stores its first argument as the owner identifier");
    Check(diplomacy.fieldF0 == nullptr, "0x005FA470 clears the field at +0xF0");
    Check(std::all_of(diplomacy.fieldF4, diplomacy.fieldF4 + sizeof(diplomacy.fieldF4) / sizeof(diplomacy.fieldF4[0]),
                      [](std::uint32_t value) { return value == kDiplomacyAIDefaultField; }),
          "0x005FA470 initializes all ten +0xF4-series fields to 0x31");
    Check(std::all_of(diplomacy.field11C, diplomacy.field11C + sizeof(diplomacy.field11C) / sizeof(diplomacy.field11C[0]),
                      [](std::uint32_t value) { return value == kDiplomacyAIDefaultField; }),
          "0x005FA470 initializes all ten +0x11C-series fields to 0x31");
    Check(std::all_of(diplomacy.field144, diplomacy.field144 + sizeof(diplomacy.field144), [](std::uint8_t value) { return value == 1; }),
          "0x005FA470 initializes all ten +0x144-series bytes to one");
    Check(diplomacy.reserved014E[0] == '#' && diplomacy.reserved014E[1] == '#', "0x005FA470 preserves the two reserved bytes at +0x14E");
    Check(diplomacy.field150 == 0xFFFFFFFFu, "0x005FA470 stores -1 at +0x150");
    Check(std::memcmp(diplomacy.ownerName, "Unknown", sizeof("Unknown")) == 0,
          "0x005FA470 copies the retail Unknown owner name through the identity constructor");
    Check(diplomacy.field90 == 0 && diplomacy.field94 == 0, "0x005FA470 clears the identity fields at +0x90 and +0x94");
    Check(diplomacy.field98 == 0 && diplomacy.historyLoggingEnabled == 0, "0x005FA470 clears the identity fields at +0x98 and +0x9C");
    Check(diplomacy.fieldA0 == 0 && diplomacy.fieldA4 == 0, "0x005FA470 clears the identity fields at +0xA0 and +0xA4");
    Check(diplomacy.fieldE4 == 5 && diplomacy.fieldE8 == 0x32 && diplomacy.fieldEC == 0,
          "0x005FA470 initializes the identity construction fields at +0xE4 through +0xEC");
    CheckEvent(0, "copy-base", std::string(kDiplomacyAIName) + "|" + PointerText(diplomacy.baseObject.name) + "|63");
    Check(events.size() == 1, "0x005FA470 does not call the guarded read helper");

    ResetHistoryDependencies();
    std::fill(reinterpret_cast<char *>(&diplomacy), reinterpret_cast<char *>(&diplomacy) + sizeof(diplomacy), '#');
    diplomacy.vtablePointer = kCorruptAIObjectVtable;
    const auto appendGuardedReadU32 = [&](std::uint32_t value) {
        guardedReadBytes.resize(guardedReadPosition + sizeof(value));
        std::memcpy(guardedReadBytes.data() + guardedReadPosition, &value, sizeof(value));
        guardedReadPosition += sizeof(value);
    };
    for (std::size_t index = 0; index < 10; ++index) {
        appendGuardedReadU32(kDiplomacyAIFieldF4Values[index]);
        appendGuardedReadU32(kDiplomacyAIField11CValues[index]);
        guardedReadBytes.push_back(kDiplomacyAIField144Values[index]);
        ++guardedReadPosition;
    }
    guardedReadPosition = 0;
    aoe2::pc::DiplomacyAIComponent *alternateDiplomacyResult =
        diplomacy.Construct005FA500(kDiplomacyAIAlternateOwnerId, kDiplomacyAIStreamDescriptor);
    Check(alternateDiplomacyResult == &diplomacy, "0x005FA500 returns the Diplomacy AI component");
    Check(diplomacy.vtablePointer == kDiplomacyAIObjectVtable, "0x005FA500 installs the Diplomacy AI vtable");
    Check(diplomacy.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005FA500 constructs the embedded object through the identity constructor");
    Check(diplomacy.baseObject.moduleTypeId == kDiplomacyAIModuleTypeId, "0x005FA500 supplies the Diplomacy AI module-type value 0x3EB");
    CheckPrefix(diplomacy.baseObject.name, kDiplomacyAIName, 0x3F, "0x005FA500 copies and zero-pads the retail Diplomacy AI name");
    Check(diplomacy.ownerId == kDiplomacyAIAlternateOwnerId, "0x005FA500 stores its first argument as the owner identifier");
    Check(diplomacy.fieldF0 == nullptr, "0x005FA500 clears the field at +0xF0");
    for (std::size_t index = 0; index < 10; ++index) {
        Check(diplomacy.fieldF4[index] == kDiplomacyAIFieldF4Values[index],
              "0x005FA500 reads sequential four-byte values into the +0xF4-series fields");
        Check(diplomacy.field11C[index] == kDiplomacyAIField11CValues[index],
              "0x005FA500 reads sequential four-byte values into the +0x11C-series fields");
        Check(diplomacy.field144[index] == kDiplomacyAIField144Values[index],
              "0x005FA500 reads sequential one-byte values into the +0x144-series fields");
    }
    Check(diplomacy.reserved014E[0] == '#' && diplomacy.reserved014E[1] == '#', "0x005FA500 preserves the two reserved bytes at +0x14E");
    Check(diplomacy.field150 == 0xFFFFFFFFu, "0x005FA500 stores -1 at +0x150");
    CheckEvent(0, "copy-base", std::string(kDiplomacyAIName) + "|" + PointerText(diplomacy.baseObject.name) + "|63");
    for (std::size_t index = 0; index < 10; ++index) {
        const std::size_t eventIndex = 1 + index * 3;
        CheckEvent(eventIndex, "read-guarded", std::to_string(kDiplomacyAIStreamDescriptor) + "|" + PointerText(&diplomacy.fieldF4[index]) + "|4");
        CheckEvent(eventIndex + 1, "read-guarded",
                   std::to_string(kDiplomacyAIStreamDescriptor) + "|" + PointerText(&diplomacy.field11C[index]) + "|4");
        CheckEvent(eventIndex + 2, "read-guarded",
                   std::to_string(kDiplomacyAIStreamDescriptor) + "|" + PointerText(&diplomacy.field144[index]) + "|1");
    }
    Check(events.size() == 31, "0x005FA500 calls the guarded read helper thirty times with one descriptor");

    ResetHistoryDependencies();
    SeedIdentity(diplomacy);
    diplomacy.vtablePointer = kCorruptAIObjectVtable;
    diplomacy.baseObject.vtablePointer = kCorruptAIObjectVtable;
    diplomacy.fieldF0 = &diplomacy;
    for (std::size_t index = 0; index < 10; ++index) {
        diplomacy.fieldF4[index] = 0x300 + static_cast<std::uint32_t>(index);
        diplomacy.field11C[index] = 0x400 + static_cast<std::uint32_t>(index);
        diplomacy.field144[index] = static_cast<std::uint8_t>(index);
    }
    diplomacy.reserved014E[0] = 'D';
    diplomacy.reserved014E[1] = 'C';
    diplomacy.field150 = 0x12345678;
    diplomacy.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    diplomacy.ScalarDestroy005FA5C0();
    Check(diplomacy.vtablePointer == kOuterAIObjectVtable,
          "0x005FA5C0 tail-jumps to the identity scalar destructor and restores the outer identity vtable");
    Check(diplomacy.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005FA5C0 restores the embedded vtable after closing the shared history stream");
    Check(diplomacy.fieldF0 == nullptr, "0x005FA5C0 clears the field at +0xF0");
    for (std::size_t index = 0; index < 10; ++index) {
        Check(diplomacy.fieldF4[index] == 0x300 + index, "0x005FA5C0 preserves each +0xF4-series field");
        Check(diplomacy.field11C[index] == 0x400 + index, "0x005FA5C0 preserves each +0x11C-series field");
        Check(diplomacy.field144[index] == index, "0x005FA5C0 preserves each +0x144-series byte");
    }
    Check(diplomacy.reserved014E[0] == 'D' && diplomacy.reserved014E[1] == 'C', "0x005FA5C0 preserves the two reserved bytes at +0x14E");
    Check(diplomacy.field150 == 0x12345678, "0x005FA5C0 preserves the field at +0x150");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x005FA5C0 clears the shared history stream");
    Check(diplomacy.fieldA0 == 0, "0x005FA5C0 clears the identity field at +0xA0");
    Check(freedPointers.empty(), "0x005FA5C0 performs no deallocation");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}},
          "0x005FA5C0 closes the shared history stream through the identity scalar destructor");

    ResetHistoryDependencies();
    SeedIdentity(diplomacy);
    diplomacy.vtablePointer = kCorruptAIObjectVtable;
    diplomacy.baseObject.vtablePointer = kCorruptAIObjectVtable;
    diplomacy.fieldF0 = &diplomacy;
    for (std::size_t index = 0; index < 10; ++index) {
        diplomacy.fieldF4[index] = 0x500 + index;
        diplomacy.field11C[index] = 0x600 + index;
        diplomacy.field144[index] = static_cast<std::uint8_t>(index + 1);
    }
    diplomacy.field150 = 0xDEADBEEF;
    diplomacy.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::DiplomacyAIComponent *diplomacyFlagsZeroResult = diplomacy.DeletingDestroy005FA4E0(0);
    Check(diplomacyFlagsZeroResult == &diplomacy, "0x005FA4E0 returns the Diplomacy AI component with flags zero");
    Check(diplomacy.vtablePointer == kOuterAIObjectVtable, "0x005FA4E0 ends with the restored identity outer vtable");
    Check(diplomacy.fieldF0 == nullptr, "0x005FA4E0 clears +0xF0 through the scalar destructor");
    Check(diplomacy.field150 == 0xDEADBEEF, "0x005FA4E0 preserves +0x150 through the scalar destructor");
    Check(freedPointers.empty(), "0x005FA4E0 does not free the Diplomacy AI component with flags zero");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "0x005FA4E0 closes the stream without freeing with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(diplomacy);
    diplomacy.vtablePointer = kCorruptAIObjectVtable;
    diplomacy.baseObject.vtablePointer = kCorruptAIObjectVtable;
    diplomacy.fieldF0 = &diplomacy;
    for (std::size_t index = 0; index < 10; ++index) {
        diplomacy.fieldF4[index] = 0x700 + index;
        diplomacy.field11C[index] = 0x800 + index;
        diplomacy.field144[index] = static_cast<std::uint8_t>(index + 2);
    }
    diplomacy.field150 = 0xFEEDFACE;
    diplomacy.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::DiplomacyAIComponent *diplomacyFlagsOneResult = diplomacy.DeletingDestroy005FA4E0(1);
    Check(diplomacyFlagsOneResult == &diplomacy, "0x005FA4E0 returns the Diplomacy AI component with flags one");
    Check(diplomacy.vtablePointer == kOuterAIObjectVtable, "0x005FA4E0 restores the identity outer vtable before freeing");
    Check(diplomacy.fieldF0 == nullptr, "0x005FA4E0 clears +0xF0 before freeing");
    Check(diplomacy.field150 == 0xFEEDFACE, "0x005FA4E0 preserves +0x150 before freeing");
    Check(freedPointers.size() == 1, "0x005FA4E0 frees only the Diplomacy AI component when bit zero is set");
    Check(freedPointers.at(0) == &diplomacy, "0x005FA4E0 passes the Diplomacy AI component to free memory");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"close", "stream"},
                  {"free", PointerText(&diplomacy)},
              },
          "0x005FA4E0 closes the stream before freeing the Diplomacy AI component");

    ResetHistoryDependencies();
    aoe2::pc::InfAIComponent inf{};
    std::fill(reinterpret_cast<char *>(&inf), reinterpret_cast<char *>(&inf) + sizeof(inf), '#');
    inf.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::InfAIComponent *infResult = inf.Construct005F6FA0(kInfAIOwnerId, kInfAIArgument008);
    Check(infResult == &inf, "0x005F6FA0 returns the InfAI component");
    Check(inf.vtablePointer == kInfAIObjectVtable, "0x005F6FA0 installs the InfAI vtable");
    Check(inf.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6FA0 constructs the embedded object through the identity constructor");
    Check(inf.baseObject.moduleTypeId == kInfAIModuleTypeId, "0x005F6FA0 supplies the InfAI module-type value 0x3ED");
    CheckPrefix(inf.baseObject.name, kInfAIName, 0x3F, "0x005F6FA0 copies and zero-pads the retail InfAI name");
    Check(inf.baseObject.name[0x3F] == '#', "0x005F6FA0 leaves the final InfAI name byte unchanged");
    Check(inf.ownerId == kInfAIOwnerId, "0x005F6FA0 stores its first argument as the owner identifier");
    Check(std::memcmp(inf.ownerName, "Unknown", sizeof("Unknown")) == 0,
          "0x005F6FA0 copies the retail Unknown owner name through the identity constructor");
    Check(inf.field90 == 0 && inf.field94 == 0, "0x005F6FA0 clears the identity fields at +0x90 and +0x94");
    Check(inf.field98 == 0 && inf.historyLoggingEnabled == 0, "0x005F6FA0 clears the identity fields at +0x98 and +0x9C");
    Check(inf.fieldA0 == 0 && inf.fieldA4 == 0, "0x005F6FA0 clears the identity fields at +0xA0 and +0xA4");
    Check(inf.fieldE4 == 5 && inf.fieldE8 == 0x32 && inf.fieldEC == 0,
          "0x005F6FA0 initializes the identity construction fields at +0xE4 through +0xEC");
    CheckEvent(0, "copy-base", std::string(kInfAIName) + "|" + PointerText(inf.baseObject.name) + "|63");

    ResetHistoryDependencies();
    SeedIdentity(inf);
    inf.vtablePointer = kCorruptAIObjectVtable;
    inf.baseObject.vtablePointer = kCorruptAIObjectVtable;
    inf.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    inf.ScalarDestroy005F6FF0();
    Check(inf.vtablePointer == kOuterAIObjectVtable,
          "0x005F6FF0 tail-jumps to the identity scalar destructor and restores the outer identity vtable");
    Check(inf.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6FF0 restores the embedded vtable after closing the shared history stream");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x005F6FF0 clears the shared history stream");
    Check(inf.fieldA0 == 0, "0x005F6FF0 clears the identity field at +0xA0");
    Check(freedPointers.empty(), "0x005F6FF0 performs no deallocation");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}},
          "0x005F6FF0 closes the shared history stream through the identity scalar destructor");

    ResetHistoryDependencies();
    SeedIdentity(inf);
    inf.vtablePointer = kCorruptAIObjectVtable;
    inf.baseObject.vtablePointer = kCorruptAIObjectVtable;
    inf.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::InfAIComponent *infFlagsZeroResult = inf.DeletingDestroy005F6FD0(0);
    Check(infFlagsZeroResult == &inf, "0x005F6FD0 returns the InfAI component with flags zero");
    Check(inf.vtablePointer == kOuterAIObjectVtable, "0x005F6FD0 ends with the restored identity outer vtable");
    Check(freedPointers.empty(), "0x005F6FD0 does not free the InfAI component with flags zero");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "0x005F6FD0 closes the stream without freeing with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(inf);
    inf.vtablePointer = kCorruptAIObjectVtable;
    inf.baseObject.vtablePointer = kCorruptAIObjectVtable;
    inf.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::InfAIComponent *infFlagsOneResult = inf.DeletingDestroy005F6FD0(1);
    Check(infFlagsOneResult == &inf, "0x005F6FD0 returns the InfAI component with flags one");
    Check(inf.vtablePointer == kOuterAIObjectVtable, "0x005F6FD0 restores the identity outer vtable before freeing");
    Check(freedPointers.size() == 1, "0x005F6FD0 frees only the InfAI component when bit zero is set");
    Check(freedPointers.at(0) == &inf, "0x005F6FD0 passes the InfAI component to free memory");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"close", "stream"},
                  {"free", PointerText(&inf)},
              },
          "0x005F6FD0 closes the stream before freeing the InfAI component");

    ResetHistoryDependencies();
    aoe2::pc::TradeAIComponent trade{};
    std::fill(reinterpret_cast<char *>(&trade), reinterpret_cast<char *>(&trade) + sizeof(trade), '#');
    trade.vtablePointer = kCorruptAIObjectVtable;
    trade.fieldF0 = 0xDEADBEEF;
    aoe2::pc::TradeAIComponent *tradeResult = trade.Construct005F5B90(kTradeAIOwnerId, kTradeAIArgument008);
    Check(tradeResult == &trade, "0x005F5B90 returns the Trade AI component");
    Check(trade.vtablePointer == kTradeAIObjectVtable, "0x005F5B90 installs the Trade AI vtable");
    Check(trade.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F5B90 constructs the embedded object through the identity constructor");
    Check(trade.baseObject.moduleTypeId == kTradeModuleTypeId, "0x005F5B90 supplies the Trade AI module-type value 0x3F2");
    CheckPrefix(trade.baseObject.name, kTradeAIName, 0x3F, "0x005F5B90 copies and zero-pads the retail Trade AI name");
    Check(trade.baseObject.name[0x3F] == '#', "0x005F5B90 leaves the final Trade AI name byte unchanged");
    Check(trade.ownerId == kTradeAIOwnerId, "0x005F5B90 stores its first argument as the owner identifier");
    Check(trade.fieldF0 == 0, "0x005F5B90 clears the Trade AI component field at +0xF0");
    Check(std::memcmp(trade.ownerName, "Unknown", sizeof("Unknown")) == 0,
          "0x005F5B90 copies the retail Unknown owner name through the identity constructor");
    Check(trade.field90 == 0 && trade.field94 == 0, "0x005F5B90 clears the identity fields at +0x90 and +0x94");
    Check(trade.field98 == 0 && trade.historyLoggingEnabled == 0, "0x005F5B90 clears the identity fields at +0x98 and +0x9C");
    Check(trade.fieldA0 == 0 && trade.fieldA4 == 0, "0x005F5B90 clears the identity fields at +0xA0 and +0xA4");
    Check(trade.fieldE4 == 5 && trade.fieldE8 == 0x32 && trade.fieldEC == 0,
          "0x005F5B90 initializes the identity construction fields at +0xE4 through +0xEC");
    CheckEvent(0, "copy-base", std::string(kTradeAIName) + "|" + PointerText(trade.baseObject.name) + "|63");

    ResetHistoryDependencies();
    std::fill(reinterpret_cast<char *>(&trade), reinterpret_cast<char *>(&trade) + sizeof(trade), '#');
    trade.vtablePointer = kCorruptAIObjectVtable;
    trade.fieldF0 = 0xDEADBEEF;
    // 0x005F5BF0 never reads its own second stack argument; RET 8 preserves it.
    aoe2::pc::TradeAIComponent *alternateTradeResult = trade.Construct005F5BF0(kTradeAIAlternateOwnerId, kTradeAIUnusedArgument008);
    Check(alternateTradeResult == &trade, "0x005F5BF0 returns the Trade AI component");
    Check(trade.vtablePointer == kTradeAIObjectVtable, "0x005F5BF0 installs the Trade AI vtable");
    Check(trade.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F5BF0 constructs the embedded object through the identity constructor");
    Check(trade.baseObject.moduleTypeId == kTradeModuleTypeId, "0x005F5BF0 supplies the Trade AI module-type value 0x3F2");
    CheckPrefix(trade.baseObject.name, kTradeAIName, 0x3F, "0x005F5BF0 copies and zero-pads the retail Trade AI name");
    Check(trade.ownerId == kTradeAIAlternateOwnerId, "0x005F5BF0 stores its first argument as the owner identifier");
    Check(trade.fieldF0 == 0, "0x005F5BF0 clears the Trade AI component field at +0xF0");
    Check(trade.field98 == 0 && trade.historyLoggingEnabled == 0, "0x005F5BF0 clears the identity fields at +0x98 and +0x9C");

    ResetHistoryDependencies();
    SeedIdentity(trade);
    trade.vtablePointer = kCorruptAIObjectVtable;
    trade.baseObject.vtablePointer = kCorruptAIObjectVtable;
    trade.fieldF0 = 0xDEADBEEF;
    trade.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    trade.ScalarDestroy005F5C20();
    Check(trade.vtablePointer == kOuterAIObjectVtable,
          "0x005F5C20 tail-jumps to the identity scalar destructor and restores the outer identity vtable");
    Check(trade.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005F5C20 restores the embedded vtable after closing the shared history stream");
    Check(trade.fieldF0 == 0, "0x005F5C20 clears the Trade AI component field at +0xF0");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x005F5C20 clears the shared history stream");
    Check(trade.fieldA0 == 0, "0x005F5C20 clears the identity field at +0xA0");
    Check(freedPointers.empty(), "0x005F5C20 performs no deallocation");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}},
          "0x005F5C20 closes the shared history stream through the identity scalar destructor");

    ResetHistoryDependencies();
    SeedIdentity(trade);
    trade.vtablePointer = kCorruptAIObjectVtable;
    trade.baseObject.vtablePointer = kCorruptAIObjectVtable;
    trade.fieldF0 = 0xDEADBEEF;
    trade.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::TradeAIComponent *tradeFlagsZeroResult = trade.DeletingDestroy005F5BD0(0);
    Check(tradeFlagsZeroResult == &trade, "0x005F5BD0 returns the Trade AI component with flags zero");
    Check(trade.vtablePointer == kOuterAIObjectVtable, "0x005F5BD0 ends with the restored identity outer vtable");
    Check(trade.fieldF0 == 0, "0x005F5BD0 clears +0xF0 through the scalar destructor");
    Check(freedPointers.empty(), "0x005F5BD0 does not free the Trade AI component with flags zero");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "0x005F5BD0 closes the stream without freeing with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(trade);
    trade.vtablePointer = kCorruptAIObjectVtable;
    trade.baseObject.vtablePointer = kCorruptAIObjectVtable;
    trade.fieldF0 = 0xDEADBEEF;
    trade.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::TradeAIComponent *tradeFlagsOneResult = trade.DeletingDestroy005F5BD0(1);
    Check(tradeFlagsOneResult == &trade, "0x005F5BD0 returns the Trade AI component with flags one");
    Check(trade.vtablePointer == kOuterAIObjectVtable, "0x005F5BD0 restores the identity outer vtable before freeing");
    Check(trade.fieldF0 == 0, "0x005F5BD0 clears +0xF0 before freeing");
    Check(freedPointers.size() == 1, "0x005F5BD0 frees only the Trade AI component when bit zero is set");
    Check(freedPointers.at(0) == &trade, "0x005F5BD0 passes the Trade AI component to free memory");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"close", "stream"},
                  {"free", PointerText(&trade)},
              },
          "0x005F5BD0 closes the stream before freeing the Trade AI component");

    ResetHistoryDependencies();
    aoe2::pc::TacticalAIComponent tactical{};
    std::fill(reinterpret_cast<char *>(&tactical), reinterpret_cast<char *>(&tactical) + sizeof(tactical), '#');
    tactical.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::TacticalAIComponent *tacticalResult = tactical.Construct005F5D90(kTacticalAIOwnerId, kTacticalAIArgument008);
    Check(tacticalResult == &tactical, "0x005F5D90 returns the Tactical AI component");
    Check(tactical.vtablePointer == kTacticalAIObjectVtable, "0x005F5D90 installs the Tactical AI vtable");
    Check(tactical.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F5D90 constructs the embedded object through the identity constructor");
    Check(tactical.baseObject.moduleTypeId == kTacticalModuleTypeId, "0x005F5D90 supplies the Tactical AI module-type value 0x3F1");
    CheckPrefix(tactical.baseObject.name, kTacticalAIName, 0x3F, "0x005F5D90 copies and zero-pads the retail TacAI name");
    Check(tactical.baseObject.name[0x3F] == '#', "0x005F5D90 leaves the final Tactical AI name byte unchanged");
    Check(tactical.ownerId == kTacticalAIOwnerId, "0x005F5D90 stores its first argument as the owner identifier");
    Check(std::memcmp(tactical.ownerName, "Unknown", sizeof("Unknown")) == 0,
          "0x005F5D90 copies the retail Unknown owner name through the identity constructor");
    Check(tactical.field90 == 0 && tactical.field94 == 0, "0x005F5D90 clears the identity fields at +0x90 and +0x94");
    Check(tactical.field98 == 0 && tactical.historyLoggingEnabled == 0, "0x005F5D90 clears the identity fields at +0x98 and +0x9C");
    Check(tactical.fieldA0 == 0 && tactical.fieldA4 == 0, "0x005F5D90 clears the identity fields at +0xA0 and +0xA4");
    Check(tactical.fieldE4 == 5 && tactical.fieldE8 == 0x32 && tactical.fieldEC == 0,
          "0x005F5D90 initializes the identity construction fields at +0xE4 through +0xEC");
    CheckEvent(0, "copy-base", std::string(kTacticalAIName) + "|" + PointerText(tactical.baseObject.name) + "|63");

    ResetHistoryDependencies();
    SeedIdentity(tactical);
    tactical.vtablePointer = kCorruptAIObjectVtable;
    tactical.baseObject.vtablePointer = kCorruptAIObjectVtable;
    tactical.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    tactical.ScalarDestroy005F5DE0();
    Check(tactical.vtablePointer == kOuterAIObjectVtable,
          "0x005F5DE0 tail-jumps to the identity scalar destructor and restores the outer identity vtable");
    Check(tactical.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005F5DE0 restores the embedded vtable after closing the shared history stream");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x005F5DE0 clears the shared history stream");
    Check(tactical.fieldA0 == 0, "0x005F5DE0 clears the identity field at +0xA0");
    Check(freedPointers.empty(), "0x005F5DE0 performs no deallocation");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}},
          "0x005F5DE0 closes the shared history stream through the identity scalar destructor");

    ResetHistoryDependencies();
    SeedIdentity(tactical);
    tactical.vtablePointer = kCorruptAIObjectVtable;
    tactical.baseObject.vtablePointer = kCorruptAIObjectVtable;
    tactical.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::TacticalAIComponent *tacticalFlagsZeroResult = tactical.DeletingDestroy005F5DC0(0);
    Check(tacticalFlagsZeroResult == &tactical, "0x005F5DC0 returns the Tactical AI component with flags zero");
    Check(tactical.vtablePointer == kOuterAIObjectVtable, "0x005F5DC0 ends with the restored identity outer vtable");
    Check(freedPointers.empty(), "0x005F5DC0 does not free the Tactical AI component with flags zero");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "0x005F5DC0 closes the stream without freeing with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(tactical);
    tactical.vtablePointer = kCorruptAIObjectVtable;
    tactical.baseObject.vtablePointer = kCorruptAIObjectVtable;
    tactical.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::TacticalAIComponent *tacticalFlagsOneResult = tactical.DeletingDestroy005F5DC0(1);
    Check(tacticalFlagsOneResult == &tactical, "0x005F5DC0 returns the Tactical AI component with flags one");
    Check(tactical.vtablePointer == kOuterAIObjectVtable, "0x005F5DC0 restores the identity outer vtable before freeing");
    Check(freedPointers.size() == 1, "0x005F5DC0 frees only the Tactical AI component when bit zero is set");
    Check(freedPointers.at(0) == &tactical, "0x005F5DC0 passes the Tactical AI component to free memory");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"close", "stream"},
                  {"free", PointerText(&tactical)},
              },
          "0x005F5DC0 closes the stream before freeing the Tactical AI component");

    ResetHistoryDependencies();
    aoe2::pc::StrategyAIComponent strategy{};
    std::fill(reinterpret_cast<char *>(&strategy), reinterpret_cast<char *>(&strategy) + sizeof(strategy), '#');
    strategy.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::StrategyAIComponent *strategyResult = strategy.Construct005F5DF0(kStrategyAIOwnerId, kStrategyAIArgument008);
    Check(strategyResult == &strategy, "0x005F5DF0 returns the Strategy AI component");
    Check(strategy.vtablePointer == kStrategyAIObjectVtable, "0x005F5DF0 installs the Strategy AI vtable");
    Check(strategy.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F5DF0 constructs the embedded object through the identity constructor");
    Check(strategy.baseObject.moduleTypeId == kStrategyAIModuleTypeId, "0x005F5DF0 supplies the Strategy AI module-type value 0x3F0");
    CheckPrefix(strategy.baseObject.name, kStrategyAIName, 0x3F, "0x005F5DF0 copies and zero-pads the retail Strategy AI name");
    Check(strategy.baseObject.name[0x3F] == '#', "0x005F5DF0 leaves the final Strategy AI name byte unchanged");
    Check(strategy.ownerId == kStrategyAIOwnerId, "0x005F5DF0 stores its first argument as the owner identifier");
    Check(std::memcmp(strategy.ownerName, "Unknown", sizeof("Unknown")) == 0,
          "0x005F5DF0 copies the retail Unknown owner name through the identity constructor");
    Check(strategy.field90 == 0 && strategy.field94 == 0, "0x005F5DF0 clears the identity fields at +0x90 and +0x94");
    Check(strategy.field98 == 0 && strategy.historyLoggingEnabled == 0, "0x005F5DF0 clears the identity fields at +0x98 and +0x9C");
    Check(strategy.fieldA0 == 0 && strategy.fieldA4 == 0, "0x005F5DF0 clears the identity fields at +0xA0 and +0xA4");
    Check(strategy.fieldE4 == 5 && strategy.fieldE8 == 0x32 && strategy.fieldEC == 0,
          "0x005F5DF0 initializes the identity construction fields at +0xE4 through +0xEC");
    CheckEvent(0, "copy-base", std::string(kStrategyAIName) + "|" + PointerText(strategy.baseObject.name) + "|63");

    ResetHistoryDependencies();
    SeedIdentity(strategy);
    strategy.vtablePointer = kCorruptAIObjectVtable;
    strategy.baseObject.vtablePointer = kCorruptAIObjectVtable;
    strategy.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    strategy.ScalarDestroy005F5E40();
    Check(strategy.vtablePointer == kOuterAIObjectVtable,
          "0x005F5E40 tail-jumps to the identity scalar destructor and restores the outer identity vtable");
    Check(strategy.baseObject.vtablePointer == kEmbeddedAIObjectVtable,
          "0x005F5E40 restores the embedded vtable after closing the shared history stream");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x005F5E40 clears the shared history stream");
    Check(strategy.fieldA0 == 0, "0x005F5E40 clears the identity field at +0xA0");
    Check(freedPointers.empty(), "0x005F5E40 performs no deallocation");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}},
          "0x005F5E40 closes the shared history stream through the identity scalar destructor");

    ResetHistoryDependencies();
    SeedIdentity(strategy);
    strategy.vtablePointer = kCorruptAIObjectVtable;
    strategy.baseObject.vtablePointer = kCorruptAIObjectVtable;
    strategy.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::StrategyAIComponent *strategyFlagsZeroResult = strategy.DeletingDestroy005F5E20(0);
    Check(strategyFlagsZeroResult == &strategy, "0x005F5E20 returns the Strategy AI component with flags zero");
    Check(strategy.vtablePointer == kOuterAIObjectVtable, "0x005F5E20 ends with the restored identity outer vtable");
    Check(freedPointers.empty(), "0x005F5E20 does not free the Strategy AI component with flags zero");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "0x005F5E20 closes the stream without freeing with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(strategy);
    strategy.vtablePointer = kCorruptAIObjectVtable;
    strategy.baseObject.vtablePointer = kCorruptAIObjectVtable;
    strategy.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::StrategyAIComponent *strategyFlagsOneResult = strategy.DeletingDestroy005F5E20(1);
    Check(strategyFlagsOneResult == &strategy, "0x005F5E20 returns the Strategy AI component with flags one");
    Check(strategy.vtablePointer == kOuterAIObjectVtable, "0x005F5E20 restores the identity outer vtable before freeing");
    Check(freedPointers.size() == 1, "0x005F5E20 frees only the Strategy AI component when bit zero is set");
    Check(freedPointers.at(0) == &strategy, "0x005F5E20 passes the Strategy AI component to free memory");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"close", "stream"},
                  {"free", PointerText(&strategy)},
              },
          "0x005F5E20 closes the stream before freeing the Strategy AI component");

    ResetHistoryDependencies();
    SeedIdentity(object);
    object.baseObject.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::AIObjectEmbedded *embeddedFlagsZeroResult = object.baseObject.DeletingDestroy005F6160(0);
    Check(embeddedFlagsZeroResult == &object.baseObject, "0x005F6160 returns the embedded object with flags zero");
    Check(object.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6160 restores the embedded vtable with flags zero");
    Check(events.empty(), "0x005F6160 does not free the embedded object with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(object);
    object.baseObject.vtablePointer = kCorruptAIObjectVtable;
    aoe2::pc::AIObjectEmbedded *embeddedFlagsOneResult = object.baseObject.DeletingDestroy005F6160(1);
    Check(embeddedFlagsOneResult == &object.baseObject, "0x005F6160 returns the embedded object with flags one");
    Check(object.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6160 restores the embedded vtable before freeing");
    Check(freedPointers.size() == 1, "0x005F6160 frees only the embedded object when bit zero is set");
    Check(freedPointers.at(0) == &object.baseObject, "0x005F6160 passes the embedded object to the free-memory helper");
    CheckEvent(0, "free", PointerText(&object.baseObject));

    ResetHistoryDependencies();
    SeedIdentity(object);
    object.vtablePointer = kCorruptAIObjectVtable;
    object.baseObject.vtablePointer = kCorruptAIObjectVtable;
    object.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    object.ScalarDestroy005F6250();
    Check(object.vtablePointer == kOuterAIObjectVtable, "0x005F6250 restores the outer vtable");
    Check(object.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6250 restores the embedded vtable after closing the stream");
    Check(object.historyLoggingEnabled == 1, "0x005F6250 preserves the history flag at +0x9C");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "0x005F6250 clears the shared history stream after closing it");
    Check(object.fieldA0 == 0, "0x005F6250 clears the field at +0xA0");
    Check(object.fieldA4 == 0xA5, "0x005F6250 preserves the separate byte at +0xA4");
    Check(object.field98 == 0xABCD1234, "0x005F6250 preserves the unknown field at +0x98");
    Check(freedPointers.empty(), "scalar destruction performs no deallocation");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "enabled scalar destruction closes the stream exactly once");

    ResetHistoryDependencies(&fakeStream);
    SeedIdentity(object);
    object.vtablePointer = kCorruptAIObjectVtable;
    object.baseObject.vtablePointer = kCorruptAIObjectVtable;
    object.historyLoggingEnabled = 0;
    object.ScalarDestroy005F6250();
    Check(object.vtablePointer == kOuterAIObjectVtable, "0x005F6250 restores the outer vtable when history is disabled");
    Check(object.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6250 restores the embedded vtable when history is disabled");
    Check(CommonAIHistoryStream_00792A3C == &fakeStream, "0x005F6250 leaves a shared stream untouched when +0x9C is zero");
    Check(object.fieldA0 == 0, "0x005F6250 clears +0xA0 even when +0x9C is zero");
    Check(events.empty(), "disabled scalar destruction closes no stream");

    ResetHistoryDependencies();
    SeedIdentity(object);
    object.vtablePointer = kCorruptAIObjectVtable;
    object.baseObject.vtablePointer = kCorruptAIObjectVtable;
    object.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::AIObjectIdentity *outerFlagsZeroResult = object.DeletingDestroy005F6190(0);
    Check(outerFlagsZeroResult == &object, "0x005F6190 returns the outer object with flags zero");
    Check(object.vtablePointer == kOuterAIObjectVtable, "0x005F6190 restores the outer vtable with flags zero");
    Check(object.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6190 restores the embedded vtable with flags zero");
    Check(freedPointers.empty(), "0x005F6190 does not free the outer object with flags zero");
    Check(events == std::vector<DependencyEvent>{{"close", "stream"}}, "0x005F6190 closes the stream but does not free with flags zero");

    ResetHistoryDependencies();
    SeedIdentity(object);
    object.vtablePointer = kCorruptAIObjectVtable;
    object.baseObject.vtablePointer = kCorruptAIObjectVtable;
    object.historyLoggingEnabled = 1;
    CommonAIHistoryStream_00792A3C = &fakeStream;
    aoe2::pc::AIObjectIdentity *outerFlagsOneResult = object.DeletingDestroy005F6190(1);
    Check(outerFlagsOneResult == &object, "0x005F6190 returns the outer object with flags one");
    Check(object.vtablePointer == kOuterAIObjectVtable, "0x005F6190 restores the outer vtable before freeing");
    Check(object.baseObject.vtablePointer == kEmbeddedAIObjectVtable, "0x005F6190 restores the embedded vtable before freeing");
    Check(freedPointers.size() == 1, "0x005F6190 frees only the outer object when bit zero is set");
    Check(freedPointers.at(0) == &object, "0x005F6190 passes the outer object to the free-memory helper");
    Check(events ==
              std::vector<DependencyEvent>{
                  {"close", "stream"},
                  {"free", PointerText(&object)},
              },
          "0x005F6190 closes the shared stream before freeing the outer object");

    constexpr std::size_t kCopiedNameBytes = 0x3F;
    object.SetOwnerIdAndName005F62B0(7, "Alice");
    Check(object.ownerId == 7, "0x005F62B0 replaces the owner identifier");
    CheckPrefix(object.ownerName, "Alice", kCopiedNameBytes, "0x005F62B0 copies and zero-pads the first 0x3F name bytes");
    CheckUncopiedOwnerNameByte(object.ownerName, kCopiedNameBytes, "0x005F62B0 leaves the final owner-name byte at +0x8F unchanged");
    Check(object.field98 == 0xABCD1234, "0x005F62B0 leaves the fields at +0x98 and +0x9C unchanged");

    char longName[81];
    std::fill(std::begin(longName), std::end(longName), 'N');
    longName[80] = '\0';
    object.SetOwnerIdAndName005F62B0(9, longName);
    Check(std::all_of(object.ownerName, object.ownerName + kCopiedNameBytes, [](char value) { return value == 'N'; }),
          "0x005F62B0 truncates a long name at 0x3F bytes");
    CheckUncopiedOwnerNameByte(object.ownerName, kCopiedNameBytes, "0x005F62B0 leaves the final owner-name byte unchanged after truncation");

    object.SetOwnerIdAndName005F62B0(11, nullptr);
    CheckPrefix(object.ownerName, "Unknown", sizeof("Unknown"), "0x005F62B0 substitutes the retail Unknown string for a null name");
    Check(object.ownerName[sizeof("Unknown")] == 'N', "0x005F62B0 copies only Unknown and its terminator on the null path");
    CheckUncopiedOwnerNameByte(object.ownerName, kCopiedNameBytes, "0x005F62B0 leaves the final owner-name byte unchanged after the null fallback");

    ResetHistoryDependencies();
    SeedIdentity(object);
    object.SetHistoryLoggingEnabled005F6310(1);
    Check(object.historyLoggingEnabled == 1, "0x005F6310 stores the enabled flag at +0x9C");
    Check(CommonAIHistoryStream_00792A3C != nullptr, "0x005F6310 installs the opened history stream");
    CheckEvent(0, "open", std::string(kAIHistoryPath) + "|" + kAIHistoryOpenMode);
    CheckEvent(1, "now", std::to_string(kCurrentTime));
    CheckEvent(2, "local", std::to_string(kCurrentTime));
    CheckEvent(4, "format-record", std::string("Common AI History File Started ") + kFormattedTime);
    CheckEvent(5, "write",
               std::string("stream|P#") + std::to_string(kOwnerId) + " " + kBaseName + ": Common AI History File Started " + kFormattedTime + "\n");
    CheckEvent(6, "flush", "stream");
    CheckEvent(7, "format-record", "");
    CheckEvent(8, "write", std::string("stream|P#") + std::to_string(kOwnerId) + "\n");
    CheckEvent(9, "flush", "stream");
    Check(events.size() == 10, "0x005F6310 startup writes the two exact history records");

    const auto countAfterFirstEnable = events.size();
    object.SetHistoryLoggingEnabled005F6310(1);
    Check(events.size() == countAfterFirstEnable, "enabling an already-open history stream is idempotent");
    Check(CommonAIHistoryStream_00792A3C != nullptr, "an already-open history stream remains installed");

    object.SetHistoryLoggingEnabled005F6310(0);
    Check(object.historyLoggingEnabled == 0, "0x005F6310 stores the disabled flag at +0x9C");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "disabling clears the shared history stream");
    CheckEvent(countAfterFirstEnable, "close", "stream");

    ResetHistoryDependencies();
    SeedIdentity(object);
    object.SetHistoryLoggingEnabled005F6310(0);
    Check(object.historyLoggingEnabled == 0, "a null stream remains null when disabling");
    Check(events.empty(), "disabling a null history stream does not close it");

    ResetHistoryDependencies();
    nextOpenResult = nullptr;
    SeedIdentity(object);
    object.SetHistoryLoggingEnabled005F6310(1);
    Check(object.historyLoggingEnabled == 1, "a failed open still stores the enabled flag");
    Check(CommonAIHistoryStream_00792A3C == nullptr, "a failed open does not install a stream");
    Check(events.size() == 4, "a failed open still retrieves and formats the current time");
    CheckEvent(0, "open", std::string(kAIHistoryPath) + "|" + kAIHistoryOpenMode);
    CheckEvent(1, "now", std::to_string(kCurrentTime));
    CheckEvent(2, "local", std::to_string(kCurrentTime));

    ResetHistoryDependencies(&fakeStream);
    SeedIdentity(object);
    CommonAIHistoryFilterOwnerId_00680A3C = kOwnerId + 1;
    aoe2::pc::AppendHistoryRecord005F63A0(&object, "action %d", 123);
    Check(events.empty(), "0x005F63A0 suppresses a record for a different owner");

    CommonAIHistoryFilterOwnerId_00680A3C = kOwnerId;
    aoe2::pc::AppendHistoryRecord005F63A0(&object, "action %d", 123);
    Check(events.size() == 3, "0x005F63A0 formats, writes, and flushes a matching owner");
    CheckEvent(0, "format-record", "action 123");
    CheckEvent(1, "write", std::string("stream|P#") + std::to_string(kOwnerId) + " " + kBaseName + ": action 123\n");
    CheckEvent(2, "flush", "stream");

    ResetHistoryDependencies(nullptr);
    SeedIdentity(object);
    CommonAIHistoryFilterOwnerId_00680A3C = -1;
    aoe2::pc::AppendHistoryRecord005F63A0(&object, "action %d", 123);
    Check(events.empty(), "0x005F63A0 suppresses a record when the stream is null");

    return 0;
}
