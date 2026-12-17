// Readable 1.0c image target range
//   0x005FB930 through 0x005FBC0F
//
// 0x005FB930 is the six-stack-argument vtable method after serializer
// 0x005FB450. It first calls bounds updater 0x005FBC20 with its five remaining
// arguments. When the first-list count is positive it calls cleanup 0x005FC0C0,
// then it unconditionally calls second-list cleanup 0x005FC110. It copies the
// plan name into +0x1F8 through bounded copier 0x00614D60 with count 0x3F.
//
// A copied name equal to "NONE", or an empty copied name, logs through
// 0x005F63A0 and returns one. An empty name is first replaced with "NULL".
// Any other name logs the retail loading message, formats the copied name with
// "%s" at 0x0066B374 through 0x0061442B, and opens it in mode "r" at
// 0x0066B0F4 through 0x006139A1. A null
// stream returns zero.
//
// Each line is read through 0x006156B0 into a 0x100-byte buffer. Lines whose
// first two non-leading-whitespace characters are both '/' are skipped. Other
// lines are scanned by 0x0061567C with "%f %f %f %f %f %f %d %s ". The first
// three parsed floats receive +0x2FC, +0x300, and +0x304 respectively. The
// fourth parsed float remains unchanged. The duplicate check calls 0x005FBFD0
// with the transformed first and second floats in that order. A non-duplicate row allocates 0x80 bytes through 0x006137B0,
// constructs through 0x005FC1B0, and appends to the first list with raw 32-bit
// increment semantics at +0xF0.
//
// At end of stream the method closes the stream through 0x00613896 and
// searches for the temporary-name suffix through 0x00614E60. If the
// copied name contains ".tmp", it passes that name to 0x006146B8. No malformed
// row is rejected and no allocation failure is guarded. Exception unwind state
// is not reconstructed here.
//
// The retail string and format addresses are 0x0067069C for "NONE",
// 0x00681180 for "NULL", 0x006812F8 for "There is no construction plan to
// load.", 0x0068133C for "Loading construction plan in file '%s'.",
// 0x00673FDC for " %c%c", 0x00681320 for
// "%f %f %f %f %f %f %d %s ", and 0x00673FD4 for ".tmp".
//
// The class and positional field names remain observational. This image has no
// usable RTTI or exported C++ symbol for this family.
// Byte-equivalence verification is still pending.

#include "conai.h"

#include <cstring>

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kPlanNameCopyLength = 0x3F;
constexpr std::uint32_t kLineBufferSize = 0x100;
constexpr std::uint32_t kRowNameBufferSize = 0x40;
constexpr std::uint32_t kConAIObjectSize = 0x80;
constexpr const char *kNoPlanName = "NONE";
constexpr const char *kEmptyPlanName = "NULL";
constexpr const char *kNoPlanMessage = "There is no construction plan to load.";
constexpr const char *kLoadingMessage = "Loading construction plan in file '%s'.";
constexpr const char *kPathFormat = "%s";
constexpr const char *kReadMode = "r";
constexpr const char *kTwoCharactersFormat = " %c%c";
constexpr const char *kRowFormat = "%f %f %f %f %f %f %d %s ";
constexpr const char *kTemporarySuffix = ".tmp";
constexpr char kSlash = '/';

void IncrementFirstListCount(std::int32_t &count) {
    std::uint32_t rawCount = static_cast<std::uint32_t>(count);
    rawCount += 1U;
    std::memcpy(&count, &rawCount, sizeof(count));
}

} // namespace

std::uint32_t ConAIComponent::LoadPlan005FB930(const char *planName, std::int32_t newField308, std::int32_t newField30C, float newField2FC,
                                               float newField300, float newField304) {
    UpdateFirstList005FBC20(newField308, newField30C, newField2FC, newField300, newField304);

    if (fieldF0 > 0) {
        DestroyFirstList005FC0C0();
    }
    DestroySecondList005FC110();

    CopyBoundedText_00614D60(field1F8, planName, kPlanNameCopyLength);

    if (std::strcmp(field1F8, kNoPlanName) == 0 || field1F8[0] == '\0') {
        if (field1F8[0] == '\0') {
            std::strcpy(field1F8, kEmptyPlanName);
        }
        CallConAIHistoryLog_005F63A0(this, kNoPlanMessage);
        return 1;
    }

    CallConAIHistoryLog_005F63A0(this, kLoadingMessage, planName);

    char line[kLineBufferSize];
    FormatText_0061442B(line, kPathFormat, field1F8);
    PCAIHistoryStream *stream = OpenAIHistoryStream_006139A1(field1F8, kReadMode);
    if (stream == nullptr) {
        return 0;
    }

    while (ReadTextLine_006156B0(line, kLineBufferSize, stream) != nullptr) {
        char firstCharacter;
        char secondCharacter;
        ScanText_0061567C(line, kTwoCharactersFormat, &firstCharacter, &secondCharacter);
        if (firstCharacter == kSlash && secondCharacter == kSlash) {
            continue;
        }

        float field50;
        float field54;
        float field58;
        float field5C;
        float field60;
        float field64;
        std::uint32_t field04;
        char field10[kRowNameBufferSize];
        ScanText_0061567C(line, kRowFormat, &field50, &field54, &field58, &field5C, &field60, &field64, &field04, field10);

        field50 += field2FC;
        field54 += field300;
        field58 += field304;

        if (FindPositionFirstOrSecondList_005FBFD0(field50, field54) != nullptr) {
            continue;
        }

        ConAIObject *item = static_cast<ConAIObject *>(AllocateMemory_006137B0(kConAIObjectSize));
        item->Construct005FC1B0(field50, field54, field58, field5C, field60, field64, field04, field10);

        ConAIObject *previous = static_cast<ConAIObject *>(fieldF4.field70);
        item->field6C = &fieldF4;
        item->field70 = previous;
        previous->field6C = item;
        fieldF4.field70 = item;
        IncrementFirstListCount(fieldF0);
    }

    CloseAIHistoryStream_00613896(stream);
    if (FindTextInString_00614E60(field1F8, kTemporarySuffix) != nullptr) {
        CallTextPathMethod_006146B8(field1F8);
    }

    return 1;
}

} // namespace aoe2::pc
