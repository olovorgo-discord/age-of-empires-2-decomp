// Readable 1.0c image target ranges:
//   0x005E8F70 through 0x005E8FFE
//   0x005E9000 through 0x005E9011
//   0x005E9020 through 0x005E903C
//   0x005DBBB0 through 0x005DBC39
//   0x005DBC60 through 0x005DBC85
//
// Ten NOP bytes at 0x005DBC86 through 0x005DBC8F complete the final grouping
// through 0x005DBC90.
//
// 0x005E8F70 reads the sample count at +0x538. A zero sample count is replaced
// by one. Ten unsigned accumulators are divided by that sample count and passed
// to the formatting helper at 0x0061442B. The format string is the 0x00680EA8
// text "fps=%lu, rend=%lu, view=%lu, map=%lu, scr=%lu, upd=%lu, snd=%lu,
// misc=%lu, oth=%lu, tot=%lu". The result is stored in the 0x100-byte buffer
// at +0x438, and the formatter's 32-bit return value is returned to the caller.
//
// The reconstruction uses snprintf. This is behaviorally safe for every possible
// input because each of the ten values is an unsigned 32-bit division result,
// each printed value has at most ten decimal digits, and the longest possible text is exactly 161 bytes plus one
// terminating byte, well below the 0x100 destination capacity.
//
// 0x005E9000 passes the window handle at +0x2C and the text buffer at +0x438
// to USER32!SetWindowTextA through the import slot at 0x006352C8. It returns
// the import result.
//
// 0x005E9020 returns immediately when the HostOptions pointer at +0x1B8 is
// null. On the null path EAX still contains the this pointer, so the original
// returns the object pointer on the 32-bit target. When the pointer is
// non-null it passes the 0xB0-byte options buffer at +0x92C and size 0xB0 to
// 0x005DBBB0 and returns that method's result.
//
// 0x005DBBB0 rejects an unsigned size greater than 0x7D0 without clearing the
// existing data. Valid calls first invoke 0x005DBC60. A null source or zero
// size still returns success after clearing. A non-null source and positive
// size allocate size+1 bytes at 0x006137B0, copy exactly size bytes, store the
// size at +0x2014, and return one on success. Whenever the pointer at +0x1C is
// non-null, the byte at +0x1E34 is set to one before returning. The original
// also calls the no-op logger at 0x005246A0 with "Host Set Options to size
// %d."; that call has no observable effect in this image and is omitted here.
//
// 0x005DBC60 clears only when the pointer at +0x04 is non-null. In that case
// it stores zero at +0x2014, frees the pointer through 0x006137BE, and clears
// +0x04. A null pointer leaves +0x2014 unchanged.
//
// Byte-equivalence verification is still pending.

#include "game_session.h"

#include "../memory/win32_abi.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

extern "C" void *AllocateMemory_006137B0(std::uint32_t size);
extern "C" void FreeMemory_006137BE(void *pointer);

extern "C" std::int32_t PC_WINAPI Import_SetWindowTextA_006352C8(
    void *window,
    const char *text);

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kMaxHostOptionsSize = 0x7D0;
constexpr std::size_t kHostOptionsBufferSize = 0xB0;

constexpr char kPerformanceFormat[] =
    "fps=%lu, rend=%lu, view=%lu, map=%lu, scr=%lu, upd=%lu, snd=%lu, "
    "misc=%lu, oth=%lu, tot=%lu";

} // namespace

std::int32_t GameSessionObject::FormatPerformanceText() {
    const std::uint32_t divisor = sampleCount == 0 ? 1 : sampleCount;

    const std::uint32_t framesPerSecond = frameCount / divisor;
    const std::uint32_t renderTimePerSample = renderTime / divisor;
    const std::uint32_t viewTimePerSample = viewTime / divisor;
    const std::uint32_t mapTimePerSample = mapTime / divisor;
    const std::uint32_t screenTimePerSample = screenTime / divisor;
    const std::uint32_t updateTimePerSample = updateTime / divisor;
    const std::uint32_t soundTimePerSample = soundTime / divisor;
    const std::uint32_t miscellaneousTimePerSample =
        miscellaneousTime / divisor;
    const std::uint32_t otherTimePerSample = otherTime / divisor;
    const std::uint32_t totalTimePerSample = totalTime / divisor;

    const int written = std::snprintf(
        performanceText,
        sizeof(performanceText),
        kPerformanceFormat,
        static_cast<unsigned long>(framesPerSecond),
        static_cast<unsigned long>(renderTimePerSample),
        static_cast<unsigned long>(viewTimePerSample),
        static_cast<unsigned long>(mapTimePerSample),
        static_cast<unsigned long>(screenTimePerSample),
        static_cast<unsigned long>(updateTimePerSample),
        static_cast<unsigned long>(soundTimePerSample),
        static_cast<unsigned long>(miscellaneousTimePerSample),
        static_cast<unsigned long>(otherTimePerSample),
        static_cast<unsigned long>(totalTimePerSample));

    return static_cast<std::int32_t>(written);
}

std::int32_t GameSessionObject::SetWindowText() {
    return Import_SetWindowTextA_006352C8(windowHandle, performanceText);
}

std::int32_t GameSessionObject::SubmitHostOptions() {
    if (hostOptions == nullptr) {
        return reinterpret_cast<std::int32_t>(this);
    }

    return hostOptions->SetOptions(
        optionsBuffer,
        static_cast<std::uint32_t>(kHostOptionsBufferSize));
}

std::int32_t HostOptions::SetOptions(
    const void *options,
    std::uint32_t size) {
    if (size > kMaxHostOptionsSize) {
        return 0;
    }

    Clear();

    if (options == nullptr || size == 0) {
        if (broadcastTarget != nullptr) {
            needsBroadcast = 1;
        }
        return 1;
    }

    optionsData = AllocateMemory_006137B0(size + 1);
    if (optionsData == nullptr) {
        return 0;
    }

    std::memcpy(optionsData, options, size);
    optionsDataSize = size;

    if (broadcastTarget != nullptr) {
        needsBroadcast = 1;
    }
    return 1;
}

void HostOptions::Clear() {
    if (optionsData == nullptr) {
        return;
    }

    optionsDataSize = 0;
    FreeMemory_006137BE(optionsData);
    optionsData = nullptr;
}

} // namespace aoe2::pc
