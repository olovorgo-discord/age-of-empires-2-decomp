#ifndef AOE2_PC_PERFORMANCE_GAME_SESSION_H
#define AOE2_PC_PERFORMANCE_GAME_SESSION_H

#include <cstddef>
#include <cstdint>

namespace aoe2::pc {

static_assert(sizeof(void *) == 4, "the PC reconstruction targets 32-bit x86");

// Provisional object layout recovered from 0x005DBBB0 and 0x005DBC60. The
// object is larger than the fields modeled here; only the offsets observed by
// the two reconstructed methods are named. The name follows the original log
// text "Host Set Options to size %d." at 0x0067F9F8.
struct HostOptions {
    std::uint8_t padding000[0x04];
    void *optionsData;
    std::uint8_t padding008[0x1C - 0x08];

    // In 0x005DBBB0 a non-null value at +0x1C sets the byte at +0x1E34. The
    // higher-level meaning of this pointer is still unknown.
    void *broadcastTarget;
    std::uint8_t padding020[0x1E34 - 0x20];
    std::uint8_t needsBroadcast;
    std::uint8_t padding1E35[0x2014 - 0x1E35];
    std::uint32_t optionsDataSize;

    std::int32_t SetOptions(const void *options, std::uint32_t size);
    void Clear();
};

static_assert(offsetof(HostOptions, optionsData) == 0x04);
static_assert(offsetof(HostOptions, broadcastTarget) == 0x1C);
static_assert(offsetof(HostOptions, needsBroadcast) == 0x1E34);
static_assert(offsetof(HostOptions, optionsDataSize) == 0x2014);
static_assert(sizeof(HostOptions) >= 0x2018);

// Provisional game-session layout recovered from 0x005E8F70, 0x005E9000, and
// 0x005E9020. The status text buffer begins at +0x438 and is followed by the
// sample count at +0x538. The ten performance accumulators begin at +0x550.
// Their names follow the fixed format string at 0x00680EA8; the actual units
// remain unknown. The object name is provisional because this image has no
// usable MSVC RTTI or exported symbol table.
struct GameSessionObject {
    void *vtablePointer;
    std::uint8_t padding004[0x2C - 0x04];
    void *windowHandle;
    std::uint8_t padding030[0x1B8 - 0x30];

    HostOptions *hostOptions;
    std::uint8_t padding1BC[0x438 - 0x1BC];

    char performanceText[0x100];
    std::uint32_t sampleCount;
    std::uint8_t padding53C[0x550 - 0x53C];

    std::uint32_t frameCount;
    std::uint8_t padding554[0x560 - 0x554];
    std::uint32_t totalTime;
    std::uint8_t padding564[0x580 - 0x564];
    std::uint32_t updateTime;
    std::uint8_t padding584[0x5A0 - 0x584];
    std::uint32_t renderTime;
    std::uint8_t padding5A4[0x5C0 - 0x5A4];
    std::uint32_t screenTime;
    std::uint8_t padding5C4[0x5E0 - 0x5C4];
    std::uint32_t otherTime;
    std::uint8_t padding5E4[0x620 - 0x5E4];
    std::uint32_t viewTime;
    std::uint8_t padding624[0x640 - 0x624];
    std::uint32_t mapTime;
    std::uint8_t padding644[0x6A0 - 0x644];
    std::uint32_t soundTime;
    std::uint8_t padding6A4[0x700 - 0x6A4];
    std::uint32_t miscellaneousTime;
    std::uint8_t padding704[0x92C - 0x704];

    std::uint8_t optionsBuffer[0xB0];

    std::int32_t FormatPerformanceText();
    std::int32_t SetWindowText();
    std::int32_t SubmitHostOptions();
};

static_assert(offsetof(GameSessionObject, windowHandle) == 0x2C);
static_assert(offsetof(GameSessionObject, hostOptions) == 0x1B8);
static_assert(offsetof(GameSessionObject, performanceText) == 0x438);
static_assert(offsetof(GameSessionObject, sampleCount) == 0x538);
static_assert(offsetof(GameSessionObject, frameCount) == 0x550);
static_assert(offsetof(GameSessionObject, totalTime) == 0x560);
static_assert(offsetof(GameSessionObject, updateTime) == 0x580);
static_assert(offsetof(GameSessionObject, renderTime) == 0x5A0);
static_assert(offsetof(GameSessionObject, screenTime) == 0x5C0);
static_assert(offsetof(GameSessionObject, otherTime) == 0x5E0);
static_assert(offsetof(GameSessionObject, viewTime) == 0x620);
static_assert(offsetof(GameSessionObject, mapTime) == 0x640);
static_assert(offsetof(GameSessionObject, soundTime) == 0x6A0);
static_assert(offsetof(GameSessionObject, miscellaneousTime) == 0x700);
static_assert(offsetof(GameSessionObject, optionsBuffer) == 0x92C);
static_assert(sizeof(GameSessionObject) >= 0x9DC);

} // namespace aoe2::pc

#endif
