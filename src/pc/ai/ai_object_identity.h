#ifndef AOE2_PC_AI_OBJECT_IDENTITY_H
#define AOE2_PC_AI_OBJECT_IDENTITY_H

#include <cstdarg>
#include <cstddef>
#include <cstdint>

using PCAIHistoryTimePoint = std::uint32_t;
struct PCAIHistoryStream;
struct PCAIHistoryCalendarTime;

extern "C" {

extern PCAIHistoryStream *CommonAIHistoryStream_00792A3C;
extern std::int32_t CommonAIHistoryFilterOwnerId_00680A3C;

PCAIHistoryStream *OpenAIHistoryStream_006139A1(const char *path, const char *mode);
int CloseAIHistoryStream_00613896(PCAIHistoryStream *stream);
std::int32_t GetCurrentAIHistoryTime_00614159(PCAIHistoryTimePoint *timePoint);
PCAIHistoryCalendarTime *ConvertAIHistoryTime_00613FF9(const PCAIHistoryTimePoint *timePoint);
const char *FormatAIHistoryTime_0061480B(const PCAIHistoryCalendarTime *calendarTime);
int FormatAIHistoryText_006154AC(char *destination, const char *format, va_list arguments);
int WriteAIHistoryRecord_006144AF(PCAIHistoryStream *stream, const char *format, ...);
int FlushAIHistoryStream_00617115(PCAIHistoryStream *stream);

} // extern "C"

namespace aoe2::pc {

// Provisional identity-bearing AI object recovered from 0x005F6100,
// 0x005F61B0, 0x005F62A0, 0x005F62B0, 0x005F6300, and 0x005F6310. The retail
// image has no usable RTTI name. Its +0x04 base subobject stores a name
// pointer at +0x08 and copies a 0x3F-byte name into +0x0C. The object also
// stores the owner identifier at +0x4C and copies a second owner name into
// +0x50. Fields at +0x98 and +0x9C remain separately modeled.
struct AIObjectIdentity {
    void *vtablePointer;
    void *baseVtable004;
    const char *baseName008;
    char baseNameBuffer00C[0x4C - 0x0C];

    std::uint32_t ownerId;
    char ownerName[0x98 - 0x50];
    std::uint32_t field98;
    std::uint32_t historyLoggingEnabled;

    std::uint32_t GetOwnerId005F62A0() const;
    void SetOwnerIdAndName005F62B0(std::uint32_t identifier, const char *name);
    std::uint32_t GetField98_005F6300() const;
    void SetHistoryLoggingEnabled005F6310(std::uint32_t enabled);
};

void AppendHistoryRecord005F63A0(AIObjectIdentity *identity, const char *format, ...);

static_assert(offsetof(AIObjectIdentity, baseVtable004) == 0x004);
static_assert(offsetof(AIObjectIdentity, baseName008) == 0x008);
static_assert(offsetof(AIObjectIdentity, baseNameBuffer00C) == 0x00C);
static_assert(sizeof(AIObjectIdentity::baseNameBuffer00C) == 0x40);
static_assert(offsetof(AIObjectIdentity, ownerId) == 0x4C);
static_assert(offsetof(AIObjectIdentity, ownerName) == 0x50);
static_assert(offsetof(AIObjectIdentity, field98) == 0x98);
static_assert(offsetof(AIObjectIdentity, historyLoggingEnabled) == 0x9C);
static_assert(sizeof(AIObjectIdentity) >= 0xA0);

} // namespace aoe2::pc

#endif
