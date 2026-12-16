// Readable 1.0c image target ranges:
//   0x005F6310 through 0x005F6390
//   0x005F63A0 through 0x005F6448
//
// Fifteen NOP bytes at 0x005F6391 through 0x005F639F separate the callables.
//
// 0x005F6310 is a 32-bit thiscall method with one stack argument. It stores
// the argument at +0x9C. A non-zero argument opens c:\aoeai.txt in mode "wa"
// only when the shared stream at 0x00792A3C is null. Opening is followed by
// the current time, local time, and formatted time calls even if the stream
// could not be opened. The startup records are then sent to 0x005F63A0.
// A zero argument closes and clears an existing shared stream.
//
// 0x005F63A0 is a 32-bit cdecl variadic function with the AI object as its
// first argument. The owner filter at 0x00680A3C permits all owners when it
// is -1, otherwise it must equal the object ID at +0x4C. A null shared stream
// suppresses the record. The original formats into a 0x400-byte stack buffer
// through 0x006154AC. An empty formatted record writes "P#%d\n". A non-empty
// record writes "P#%d %s: %s\n" using the object ID and base-name buffer at
// +0x0C. Both paths flush the shared stream through 0x00617115.
//
// The unresolved helper and global addresses are 0x006139A1, 0x00613896,
// 0x00614159, 0x00613FF9, 0x0061480B, 0x006154AC, 0x006144AF, 0x00617115,
// 0x00792A3C, and 0x00680A3C.
//
// Byte-equivalence verification is still pending.

#include "ai_object_identity.h"

#include <cstdarg>
#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

namespace {

constexpr std::size_t kHistoryMessageBufferSize = 0x400;
constexpr char kAIHistoryPath[] = "c:\\aoeai.txt";
constexpr char kAIHistoryOpenMode[] = "wa";
constexpr char kAIHistoryStartupFormat[] = "Common AI History File Started %s";
constexpr char kAIHistoryEmptyFormat[] = "";
constexpr char kAIHistoryIdOnlyFormat[] = "P#%d\n";
constexpr char kAIHistoryDetailFormat[] = "P#%d %s: %s\n";
constexpr std::int32_t kAllOwners = -1;

} // namespace

void AIObjectIdentity::SetHistoryLoggingEnabled005F6310(std::uint32_t enabled) {
    historyLoggingEnabled = enabled;

    if (enabled != 0) {
        if (CommonAIHistoryStream_00792A3C != nullptr) {
            return;
        }

        CommonAIHistoryStream_00792A3C = OpenAIHistoryStream_006139A1(kAIHistoryPath, kAIHistoryOpenMode);

        PCAIHistoryTimePoint currentTime = 0;
        GetCurrentAIHistoryTime_00614159(&currentTime);
        PCAIHistoryCalendarTime *calendarTime = ConvertAIHistoryTime_00613FF9(&currentTime);
        const char *formattedTime = FormatAIHistoryTime_0061480B(calendarTime);

        AppendHistoryRecord005F63A0(this, kAIHistoryStartupFormat, formattedTime);
        AppendHistoryRecord005F63A0(this, kAIHistoryEmptyFormat);
        return;
    }

    if (CommonAIHistoryStream_00792A3C != nullptr) {
        CloseAIHistoryStream_00613896(CommonAIHistoryStream_00792A3C);
        CommonAIHistoryStream_00792A3C = nullptr;
    }
}

void AppendHistoryRecord005F63A0(AIObjectIdentity *identity, const char *format, ...) {
    const std::int32_t filteredOwnerId = CommonAIHistoryFilterOwnerId_00680A3C;
    if (filteredOwnerId != kAllOwners && static_cast<std::uint32_t>(filteredOwnerId) != identity->ownerId) {
        return;
    }

    PCAIHistoryStream *stream = CommonAIHistoryStream_00792A3C;
    if (stream == nullptr) {
        return;
    }

    char message[kHistoryMessageBufferSize];
    va_list arguments;
    va_start(arguments, format);
    FormatAIHistoryText_006154AC(message, format, arguments);
    va_end(arguments);

    if (message[0] == '\0') {
        WriteAIHistoryRecord_006144AF(stream, kAIHistoryIdOnlyFormat, identity->ownerId);
    } else {
        WriteAIHistoryRecord_006144AF(stream, kAIHistoryDetailFormat, identity->ownerId, identity->baseNameBuffer00C, message);
    }

    FlushAIHistoryStream_00617115(stream);
}

} // namespace aoe2::pc
