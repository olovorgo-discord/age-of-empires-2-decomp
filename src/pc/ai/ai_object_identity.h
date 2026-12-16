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
void FreeMemory_006137BE(void *pointer);

} // extern "C"

namespace aoe2::pc {

// Provisional embedded identity object recovered from 0x005F6100 and the
// lifecycle pair at 0x005F6160 and 0x005F6180. The retail image supplies the
// vtable address, but it has no usable C++ RTTI name for this subobject.
struct AIObjectEmbedded {
    void *vtablePointer;

    AIObjectEmbedded *DeletingDestroy005F6160(std::uint32_t deletingFlags);
    void ScalarDestroy005F6180();
};

// Provisional identity-bearing AI object recovered from 0x005F6100,
// 0x005F6160, 0x005F6180, 0x005F6190, 0x005F61B0, 0x005F6250, 0x005F62A0,
// 0x005F62B0, 0x005F6300, and 0x005F6310. The embedded object at +0x04 has
// its own vtable at 0x00648EE0 and stores a name pointer at outer +0x08. A
// name supplied to its constructor is copied into the 0x40-byte region at
// outer +0x0C. The outer object stores an owner identifier at +0x4C and a
// second owner-name buffer beginning at +0x50. Fields at +0x98, +0x9C,
// +0xA0, and +0xA4 remain separately modeled.
struct AIObjectIdentity {
    void *vtablePointer;
    AIObjectEmbedded baseObject;
    const char *baseName008;
    char baseNameBuffer00C[0x4C - 0x0C];

    std::uint32_t ownerId;
    char ownerName[0x98 - 0x50];
    std::uint32_t field98;
    std::uint32_t historyLoggingEnabled;
    std::uint32_t fieldA0;
    std::uint8_t fieldA4;

    AIObjectIdentity *DeletingDestroy005F6190(std::uint32_t deletingFlags);
    void ScalarDestroy005F6250();

    std::uint32_t GetOwnerId005F62A0() const;
    void SetOwnerIdAndName005F62B0(std::uint32_t identifier, const char *name);
    std::uint32_t GetField98_005F6300() const;
    void SetHistoryLoggingEnabled005F6310(std::uint32_t enabled);
};

void AppendHistoryRecord005F63A0(AIObjectIdentity *identity, const char *format, ...);

static_assert(offsetof(AIObjectEmbedded, vtablePointer) == 0x000);
static_assert(sizeof(AIObjectEmbedded) == 0x004);
static_assert(offsetof(AIObjectIdentity, baseObject) == 0x004);
static_assert(offsetof(AIObjectIdentity, baseName008) == 0x008);
static_assert(offsetof(AIObjectIdentity, baseNameBuffer00C) == 0x00C);
static_assert(sizeof(AIObjectIdentity::baseNameBuffer00C) == 0x40);
static_assert(offsetof(AIObjectIdentity, ownerId) == 0x4C);
static_assert(offsetof(AIObjectIdentity, ownerName) == 0x50);
static_assert(offsetof(AIObjectIdentity, field98) == 0x98);
static_assert(offsetof(AIObjectIdentity, historyLoggingEnabled) == 0x9C);
static_assert(offsetof(AIObjectIdentity, fieldA0) == 0xA0);
static_assert(offsetof(AIObjectIdentity, fieldA4) == 0xA4);
static_assert(sizeof(AIObjectIdentity) >= 0xA8);

} // namespace aoe2::pc

#endif
