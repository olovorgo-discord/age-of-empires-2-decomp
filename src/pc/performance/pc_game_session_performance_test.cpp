// Behavior test for PC callables 0x005DBBB0, 0x005DBC60, 0x005E8F70,
// 0x005E9000, and 0x005E9020.

#include "game_session.h"

#include "../memory/win32_abi.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

using aoe2::pc::GameSessionObject;
using aoe2::pc::HostOptions;

constexpr int kMismatch = 2;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

struct SetWindowTextCall {
    void *window;
    std::string text;
};

struct FreeCall {
    void *pointer;
};

std::vector<std::uint32_t> allocationSizes;
std::vector<FreeCall> freeCalls;
std::vector<SetWindowTextCall> setWindowTextCalls;
void *nextAllocation = nullptr;

} // namespace

extern "C" void *AllocateMemory_006137B0(std::uint32_t size) {
    allocationSizes.push_back(size);
    return nextAllocation;
}

extern "C" void FreeMemory_006137BE(void *pointer) {
    freeCalls.push_back({pointer});
}

extern "C" std::int32_t PC_WINAPI Import_SetWindowTextA_006352C8(
    void *window,
    const char *text) {
    setWindowTextCalls.push_back({window, text});
    return 17;
}

void TestHostOptionsLifecycle() {
    HostOptions options{};
    options.broadcastTarget = &options;

    static std::uint8_t originalData[0xB0]{};
    originalData[0] = 0x12;
    originalData[0xAF] = 0x34;
    static std::uint8_t allocationData[0xB1]{};
    allocationData[0xB0] = 0xA5;

    allocationSizes.clear();
    freeCalls.clear();
    nextAllocation = allocationData;
    options.optionsData = originalData;
    options.optionsDataSize = sizeof(originalData);
    options.needsBroadcast = 0;

    Check(options.SetOptions(originalData, sizeof(originalData)) == 1,
          "0x005DBBB0 returns one for a valid 0xB0-byte options block");
    Check(allocationSizes.size() == 1,
          "0x005DBBB0 allocates one replacement options buffer");
    Check(allocationSizes.at(0) == 0xB1,
          "0x005DBBB0 allocates size plus one bytes");
    Check(freeCalls.size() == 1,
          "0x005DBC60 frees the previous options buffer");
    Check(freeCalls.at(0).pointer == originalData,
          "0x005DBC60 frees the original options pointer");
    Check(options.optionsData == allocationData,
          "0x005DBBB0 stores the new options pointer at +0x04");
    Check(options.optionsDataSize == 0xB0,
          "0x005DBBB0 stores the new size at +0x2014");
    Check(std::memcmp(options.optionsData, originalData, 0xB0) == 0,
          "0x005DBBB0 copies exactly 0xB0 option bytes");
    Check(static_cast<std::uint8_t *>(options.optionsData)[0xB0] == 0xA5,
          "0x005DBBB0 copies exactly size bytes and leaves +size unwritten");
    Check(options.needsBroadcast == 1,
          "0x005DBBB0 sets +0x1E34 when +0x1C is non-null");

    HostOptions noBroadcast{};
    noBroadcast.broadcastTarget = nullptr;
    noBroadcast.needsBroadcast = 0;
    nextAllocation = allocationData;
    allocationSizes.clear();
    freeCalls.clear();
    Check(noBroadcast.SetOptions(originalData, sizeof(originalData)) == 1,
          "0x005DBBB0 succeeds without a broadcast target");
    Check(noBroadcast.needsBroadcast == 0,
          "0x005DBBB0 leaves +0x1E34 unchanged when +0x1C is null");
    Check(noBroadcast.SetOptions(nullptr, 0) == 1,
          "0x005DBBB0 accepts a null source and zero-size value");
    Check(noBroadcast.needsBroadcast == 0,
          "the zero-size path still leaves +0x1E34 unchanged without a target");
    Check(allocationSizes.size() == 1,
          "the null source and zero-size path does not allocate");

    options.needsBroadcast = 0;
    Check(options.SetOptions(nullptr, 0xB0) == 1,
          "0x005DBBB0 accepts a null source after clearing");
    Check(freeCalls.size() == 2,
          "0x005DBBB0 clears the previous buffer before the null-source early return");
    Check(options.optionsData == nullptr,
          "0x005DBBB0 clears +0x04 on the null-source early return");
    Check(options.optionsDataSize == 0,
          "0x005DBC60 clears +0x2014 when +0x04 is non-null");
    Check(options.needsBroadcast == 1,
          "0x005DBBB0 sets the broadcast flag on the null-source early return");

    options.needsBroadcast = 0;
    options.optionsDataSize = 0x123;
    options.Clear();
    Check(options.optionsDataSize == 0x123,
          "0x005DBC60 leaves +0x2014 unchanged when +0x04 is null");

    options.optionsData = allocationData;
    options.optionsDataSize = 0xB0;
    allocationSizes.clear();
    freeCalls.clear();
    Check(options.SetOptions(originalData, 0x7D1) == 0,
          "0x005DBBB0 rejects a size larger than 0x7D0");
    Check(allocationSizes.empty(),
          "0x005DBBB0 does not allocate after rejecting the size");
    Check(freeCalls.empty(),
          "0x005DBBB0 does not clear an existing buffer after rejecting the size");
    Check(options.optionsData == allocationData,
          "0x005DBBB0 preserves +0x04 after rejecting the size");
    Check(options.optionsDataSize == 0xB0,
          "0x005DBBB0 preserves +0x2014 after rejecting the size");
    Check(options.needsBroadcast == 0,
          "0x005DBBB0 preserves the broadcast flag after rejecting the size");

    allocationSizes.clear();
    freeCalls.clear();
    nextAllocation = nullptr;
    options.optionsData = originalData;
    options.optionsDataSize = 0xB0;
    Check(options.SetOptions(originalData, 0xB0) == 0,
          "0x005DBBB0 returns zero when allocation fails");
    Check(allocationSizes.size() == 1,
          "0x005DBBB0 attempts one allocation before detecting failure");
    Check(freeCalls.size() == 1,
          "0x005DBBB0 clears the previous allocation before replacing it");
    Check(freeCalls.at(0).pointer == originalData,
          "0x005DBBB0 frees the previous allocation before detecting failure");
    Check(options.optionsData == nullptr,
          "0x005DBBB0 stores the failed null allocation at +0x04");
    Check(options.optionsDataSize == 0,
          "0x005DBC60 clears +0x2014 before the failed replacement allocation");
    Check(options.needsBroadcast == 0,
          "0x005DBBB0 leaves the prior broadcast flag unchanged on allocation failure");
}

void TestPerformanceText() {
    GameSessionObject session{};
    session.sampleCount = 2;
    session.frameCount = 10;
    session.renderTime = 20;
    session.viewTime = 30;
    session.mapTime = 40;
    session.screenTime = 50;
    session.updateTime = 60;
    session.soundTime = 70;
    session.miscellaneousTime = 80;
    session.otherTime = 90;
    session.totalTime = 100;

    const std::int32_t written = session.FormatPerformanceText();
    const char *expected =
        "fps=5, rend=10, view=15, map=20, scr=25, upd=30, snd=35, misc=40, "
        "oth=45, tot=50";

    Check(std::strcmp(session.performanceText, expected) == 0,
          "0x005E8F70 formats all ten averaged performance counters in order");
    Check(written == static_cast<std::int32_t>(std::strlen(expected)),
          "0x005E8F70 returns the number of formatted text bytes");

    GameSessionObject extreme{};
    extreme.sampleCount = 1;
    const std::uint32_t maxValue = std::numeric_limits<std::uint32_t>::max();
    extreme.frameCount = maxValue;
    extreme.renderTime = maxValue;
    extreme.viewTime = maxValue;
    extreme.mapTime = maxValue;
    extreme.screenTime = maxValue;
    extreme.updateTime = maxValue;
    extreme.soundTime = maxValue;
    extreme.miscellaneousTime = maxValue;
    extreme.otherTime = maxValue;
    extreme.totalTime = maxValue;

    const std::int32_t extremeWritten = extreme.FormatPerformanceText();
    Check(extremeWritten == 161,
          "the largest possible ten-counter text is 161 bytes");
    Check(std::strcmp(
              extreme.performanceText,
              "fps=4294967295, rend=4294967295, view=4294967295, "
              "map=4294967295, scr=4294967295, upd=4294967295, "
              "snd=4294967295, misc=4294967295, oth=4294967295, "
              "tot=4294967295") == 0,
          "0x005E8F70 formats the maximum unsigned values without truncation");

    std::memset(session.performanceText, 0, sizeof(session.performanceText));
    session.sampleCount = 0;
    session.frameCount = 3;
    session.renderTime = 3;
    session.viewTime = 3;
    session.mapTime = 3;
    session.screenTime = 3;
    session.updateTime = 3;
    session.soundTime = 3;
    session.miscellaneousTime = 3;
    session.otherTime = 3;
    session.totalTime = 3;

    session.FormatPerformanceText();
    Check(std::strcmp(
              session.performanceText,
              "fps=3, rend=3, view=3, map=3, scr=3, upd=3, snd=3, misc=3, "
              "oth=3, tot=3") == 0,
          "0x005E8F70 substitutes one for a zero sample count");

    void *window = &session;
    session.windowHandle = window;
    setWindowTextCalls.clear();
    const std::int32_t setTextResult = session.SetWindowText();
    Check(setTextResult == 17,
          "0x005E9000 returns the USER32 SetWindowTextA result");
    Check(setWindowTextCalls.size() == 1,
          "0x005E9000 calls SetWindowTextA once");
    if (!setWindowTextCalls.empty()) {
        Check(setWindowTextCalls.at(0).window == window,
              "0x005E9000 passes +0x2C as the window handle");
        Check(setWindowTextCalls.at(0).text == session.performanceText,
              "0x005E9000 passes +0x438 as the text pointer");
    }
}

void TestSubmitHostOptions() {
    HostOptions options{};
    options.broadcastTarget = &options;
    static std::uint8_t allocationData[0xB1]{};
    allocationSizes.clear();
    freeCalls.clear();
    nextAllocation = allocationData;

    GameSessionObject session{};
    session.hostOptions = &options;
    std::memcpy(session.optionsBuffer, "host options block", 18);

    const std::int32_t submitted = session.SubmitHostOptions();
    Check(submitted == 1,
          "0x005E9020 returns the result of 0x005DBBB0 when +0x1B8 is non-null");
    Check(allocationSizes.size() == 1,
          "0x005E9020 submits the options buffer to 0x005DBBB0");
    Check(allocationSizes.at(0) == 0xB1,
          "0x005E9020 submits a 0xB0-byte options block");
    Check(options.optionsDataSize == 0xB0,
          "0x005E9020 transfers the 0xB0-byte options size to the sink");
    Check(std::memcmp(
              options.optionsData,
              session.optionsBuffer,
              sizeof(session.optionsBuffer)) == 0,
          "0x005E9020 transfers the full options buffer to the sink");

    session.hostOptions = nullptr;
    allocationSizes.clear();
    freeCalls.clear();
    const std::int32_t nullSinkResult = session.SubmitHostOptions();
    Check(nullSinkResult == reinterpret_cast<std::int32_t>(&session),
          "0x005E9020 returns this on the null +0x1B8 path");
    Check(allocationSizes.empty() && freeCalls.empty(),
          "0x005E9020 makes no dependency calls on the null +0x1B8 path");
}

int main() {
    try {
        TestHostOptionsLifecycle();
        TestPerformanceText();
        TestSubmitHostOptions();
    } catch (int result) {
        return result;
    }

    return 0;
}
