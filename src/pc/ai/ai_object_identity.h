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
char *CopyBoundedText_00614D60(char *destination, const char *source, std::uint32_t count);

} // extern "C"

namespace aoe2::pc {

// Provisional embedded identity object recovered from 0x005F6100 and the
// lifecycle pair at 0x005F6160 and 0x005F6180. The constructor receives a
// name and a small module-type value. It stores the value at embedded +0x04
// and copies the name into the 0x40-byte region at embedded +0x08. The retail
// image supplies the vtable address but has no usable C++ RTTI name.
struct AIObjectEmbedded {
    void *vtablePointer;
    std::uint32_t moduleTypeId;
    char name[0x4C - 0x0C];

    AIObjectEmbedded *Construct005F6100(const char *name, std::uint32_t moduleTypeId);
    AIObjectEmbedded *DeletingDestroy005F6160(std::uint32_t deletingFlags);
    void ScalarDestroy005F6180();
};

// Provisional identity-bearing AI object recovered from 0x005F6100 through
// 0x005F6310 and 0x005F63A0. The embedded object at +0x04 spans 0x48 bytes.
// The outer object stores an owner identifier at +0x4C and a 0x40-byte
// owner-name region at +0x50. The fields at +0x90 and +0x94 are initialized
// separately. Fields at +0x98, +0x9C, +0xA0, and +0xA4 also remain separately
// modeled. Construction initializes +0xE4, +0xE8, and +0xEC, and derived AI
// constructors immediately initialize fields beginning at +0xF0.
struct AIObjectIdentity {
    void *vtablePointer;
    AIObjectEmbedded baseObject;

    std::uint32_t ownerId;
    char ownerName[0x90 - 0x50];
    std::uint32_t field90;
    std::uint32_t field94;
    std::uint32_t field98;
    std::uint32_t historyLoggingEnabled;
    std::uint32_t fieldA0;
    std::uint8_t fieldA4;
    std::uint8_t reserved00A5[0xE4 - 0xA5];
    std::uint32_t fieldE4;
    std::uint32_t fieldE8;
    std::uint32_t fieldEC;

    AIObjectIdentity *Construct005F61B0(const char *name, std::uint32_t moduleTypeId, std::uint32_t ownerId, std::uint32_t unusedArgument010);
    AIObjectIdentity *DeletingDestroy005F6190(std::uint32_t deletingFlags);
    void ScalarDestroy005F6250();

    std::uint32_t GetOwnerId005F62A0() const;
    void SetOwnerIdAndName005F62B0(std::uint32_t identifier, const char *name);
    std::uint32_t GetField98_005F6300() const;
    void SetHistoryLoggingEnabled005F6310(std::uint32_t enabled);
};

void AppendHistoryRecord005F63A0(AIObjectIdentity *identity, const char *format, ...);

static_assert(offsetof(AIObjectEmbedded, vtablePointer) == 0x000);
static_assert(offsetof(AIObjectEmbedded, moduleTypeId) == 0x004);
static_assert(offsetof(AIObjectEmbedded, name) == 0x008);
static_assert(sizeof(AIObjectEmbedded::name) == 0x040);
static_assert(sizeof(AIObjectEmbedded) == 0x048);
static_assert(offsetof(AIObjectIdentity, baseObject) == 0x004);
static_assert(offsetof(AIObjectIdentity, ownerId) == 0x04C);
static_assert(offsetof(AIObjectIdentity, ownerName) == 0x050);
static_assert(sizeof(AIObjectIdentity::ownerName) == 0x040);
static_assert(offsetof(AIObjectIdentity, field90) == 0x090);
static_assert(offsetof(AIObjectIdentity, field94) == 0x094);
static_assert(offsetof(AIObjectIdentity, field98) == 0x098);
static_assert(offsetof(AIObjectIdentity, historyLoggingEnabled) == 0x09C);
static_assert(offsetof(AIObjectIdentity, fieldA0) == 0x0A0);
static_assert(offsetof(AIObjectIdentity, fieldA4) == 0x0A4);
static_assert(offsetof(AIObjectIdentity, fieldE4) == 0x0E4);
static_assert(offsetof(AIObjectIdentity, fieldE8) == 0x0E8);
static_assert(offsetof(AIObjectIdentity, fieldEC) == 0x0EC);
static_assert(sizeof(AIObjectIdentity) == 0x0F0);

} // namespace aoe2::pc

#endif
