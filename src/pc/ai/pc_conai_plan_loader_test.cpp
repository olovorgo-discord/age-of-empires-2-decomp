// Native behavior coverage for 0x005FB930.

#include "conai.h"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using aoe2::pc::AIObjectIdentity;
using aoe2::pc::ConAIComponent;
using aoe2::pc::ConAIObject;

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kSeed = 0xA5;
constexpr std::uint32_t kDeletingFlags = 1;
constexpr const char *kNoPlanMessage = "There is no construction plan to load.";
constexpr const char *kLoadingMessage = "Loading construction plan in file '%s'.";
constexpr const char *kTwoCharactersFormat = " %c%c";
constexpr const char *kRowFormat = "%f %f %f %f %f %f %d %s ";

struct DestroyCall {
    ConAIObject *object;
    std::uint32_t flags;
};

struct HistoryCall {
    AIObjectIdentity *identity;
    std::string format;
    const char *argument;
};

struct FormatCall {
    std::string format;
    std::string value;
};

struct OpenCall {
    std::string path;
    std::string mode;
};

struct ReadCall {
    std::uint32_t count;
    PCAIHistoryStream *stream;
};

struct ScanCall {
    std::string text;
    std::string format;
};

struct CopyCall {
    char *destination;
    std::string source;
    std::uint32_t count;
};

struct FindTextCall {
    std::string text;
    std::string needle;
};

std::vector<DestroyCall> destroyCalls;
std::vector<HistoryCall> historyCalls;
std::vector<FormatCall> formatCalls;
std::vector<OpenCall> openCalls;
std::vector<ReadCall> readCalls;
std::vector<ScanCall> scanCalls;
std::vector<CopyCall> copyCalls;
std::vector<FindTextCall> findTextCalls;
std::vector<std::uint32_t> allocationCalls;
std::vector<const char *> textPathCalls;
std::vector<PCAIHistoryStream *> closeCalls;
std::vector<std::string> inputLines;
std::size_t inputLineIndex;
PCAIHistoryStream *openedStream;
bool openSucceeds;
ConAIObject allocatedObjects[4];
std::size_t allocatedObjectIndex;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void Seed(ConAIObject &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kSeed);
}

void Seed(ConAIComponent &component) {
    std::fill(reinterpret_cast<std::uint8_t *>(&component), reinterpret_cast<std::uint8_t *>(&component) + sizeof(component), kSeed);
}

void InitializeEmptyComponent(ConAIComponent &component) {
    Seed(component);
    component.fieldF0 = 0;
    component.field174 = 0;
    component.fieldF4.field6C = &component.fieldF4;
    component.fieldF4.field70 = &component.fieldF4;
    component.field178.field6C = &component.field178;
    component.field178.field70 = &component.field178;
}

void LinkList(ConAIObject &sentinel, ConAIObject *items, std::size_t itemCount) {
    sentinel.field6C = itemCount == 0 ? &sentinel : &items[0];
    sentinel.field70 = itemCount == 0 ? &sentinel : &items[itemCount - 1];

    for (std::size_t index = 0; index < itemCount; ++index) {
        items[index].field6C = index + 1 == itemCount ? &sentinel : &items[index + 1];
        items[index].field70 = index == 0 ? &sentinel : &items[index - 1];
    }
}

void CheckContains(const std::vector<HistoryCall> &calls, std::size_t index, const char *format, const char *argument, const char *what) {
    Check(index < calls.size(), what);
    if (index >= calls.size()) {
        return;
    }
    Check(calls[index].format == format, what);
    Check(calls[index].argument == argument, what);
}

void CheckNoPlan(ConAIComponent &component, const char *name, const char *storedName) {
    Check(component.field308 == 100, "0x005FB930 stores its second argument at +0x308");
    Check(component.field30C == 80, "0x005FB930 stores its third argument at +0x30C");
    Check(component.field2FC == 10.0f, "0x005FB930 stores its fourth argument at +0x2FC");
    Check(component.field300 == 20.0f, "0x005FB930 stores its fifth argument at +0x300");
    Check(component.field304 == 30.0f, "0x005FB930 stores its sixth argument at +0x304");
    Check(std::strcmp(component.field1F8, storedName) == 0, name);
    Check(static_cast<std::uint8_t>(component.field1F8[0x3F]) == kSeed, "0x005FB930 leaves the byte after its 0x3F-byte plan-name span unchanged");
    Check(historyCalls.size() == 1, "a NONE or empty plan logs one history record");
    Check(historyCalls[0].identity == static_cast<AIObjectIdentity *>(&component), "0x005FB930 passes the ConAI component itself to history logging");
    CheckContains(historyCalls, 0, kNoPlanMessage, nullptr, "the no-plan history record has no plan argument");
    Check(openCalls.empty() && readCalls.empty() && closeCalls.empty(), "a NONE or empty plan opens no file");
    Check(allocationCalls.empty() && textPathCalls.empty(), "a NONE or empty plan allocates no item and removes no file");
}

} // namespace

extern "C" {

void FreeMemory_006137BE(void *pointer) {
    (void)pointer;
}

void CallConAIObjectSetter005FD840(ConAIObject *object, float value) {
    object->field50 = value;
}

void CallConAIObjectSetter005FD850(ConAIObject *object, float value) {
    object->field54 = value;
}

void CallConAIObjectSetter005FD860(ConAIObject *object, float value) {
    object->field58 = value;
}

int CloseAIHistoryStream_00613896(PCAIHistoryStream *stream) {
    closeCalls.push_back(stream);
    return 0;
}

char *CopyBoundedText_00614D60(char *destination, const char *source, std::uint32_t count) {
    copyCalls.push_back({destination, source == nullptr ? "" : source, count});
    for (std::uint32_t index = 0; index < count; ++index) {
        if (*source == '\0') {
            destination[index] = '\0';
        } else {
            destination[index] = *source++;
        }
    }
    return destination;
}

void CallConAIHistoryLog_005F63A0(AIObjectIdentity *identity, const char *format, ...) {
    const char *argument = nullptr;
    va_list arguments;
    va_start(arguments, format);
    if (std::strcmp(format, kLoadingMessage) == 0) {
        argument = va_arg(arguments, const char *);
    }
    va_end(arguments);
    historyCalls.push_back({identity, format == nullptr ? "" : format, argument});
}

int FormatText_0061442B(char *destination, const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const char *value = va_arg(arguments, const char *);
    va_end(arguments);
    formatCalls.push_back({format == nullptr ? "" : format, value == nullptr ? "" : value});
    std::strcpy(destination, value);
    return static_cast<int>(std::strlen(destination));
}

PCAIHistoryStream *OpenAIHistoryStream_006139A1(const char *path, const char *mode) {
    openCalls.push_back({path == nullptr ? "" : path, mode == nullptr ? "" : mode});
    return openSucceeds ? openedStream : nullptr;
}

char *ReadTextLine_006156B0(char *destination, std::uint32_t count, PCAIHistoryStream *stream) {
    readCalls.push_back({count, stream});
    if (inputLineIndex >= inputLines.size()) {
        return nullptr;
    }

    const std::string &line = inputLines[inputLineIndex++];
    const std::size_t length = line.size() < count - 1 ? line.size() : count - 1;
    std::memcpy(destination, line.data(), length);
    destination[length] = '\0';
    return destination;
}

int ScanText_0061567C(const char *text, const char *format, ...) {
    scanCalls.push_back({text == nullptr ? "" : text, format == nullptr ? "" : format});

    va_list arguments;
    va_start(arguments, format);

    if (std::strcmp(format, kTwoCharactersFormat) == 0) {
        const char *cursor = text;
        while (*cursor != '\0' && std::isspace(static_cast<unsigned char>(*cursor)) != 0) {
            ++cursor;
        }
        char *first = va_arg(arguments, char *);
        char *second = va_arg(arguments, char *);
        *first = *cursor++;
        *second = *cursor;
        va_end(arguments);
        return 2;
    }

    if (std::strcmp(format, kRowFormat) == 0) {
        float *first = va_arg(arguments, float *);
        float *second = va_arg(arguments, float *);
        float *third = va_arg(arguments, float *);
        float *fourth = va_arg(arguments, float *);
        float *fifth = va_arg(arguments, float *);
        float *sixth = va_arg(arguments, float *);
        int *identifier = va_arg(arguments, int *);
        char *name = va_arg(arguments, char *);
        const int count = std::sscanf(text, "%f %f %f %f %f %f %d %s", first, second, third, fourth, fifth, sixth, identifier, name);
        va_end(arguments);
        return count;
    }

    va_end(arguments);
    return 0;
}

char *FindTextInString_00614E60(char *text, const char *needle) {
    findTextCalls.push_back({text == nullptr ? "" : text, needle == nullptr ? "" : needle});
    return std::strstr(text, needle);
}

int CallTextPathMethod_006146B8(const char *text) {
    textPathCalls.push_back(text);
    return 0;
}

void *AllocateMemory_006137B0(std::uint32_t size) {
    allocationCalls.push_back(size);
    if (allocatedObjectIndex >= sizeof(allocatedObjects) / sizeof(allocatedObjects[0])) {
        return nullptr;
    }
    return &allocatedObjects[allocatedObjectIndex++];
}

} // extern "C"

namespace {

void __fastcall RecordDestroy(ConAIObject *object, std::uintptr_t, std::uint32_t flags) {
    destroyCalls.push_back({object, flags});
}

void ResetGlobals() {
    destroyCalls.clear();
    historyCalls.clear();
    formatCalls.clear();
    openCalls.clear();
    readCalls.clear();
    scanCalls.clear();
    copyCalls.clear();
    findTextCalls.clear();
    allocationCalls.clear();
    textPathCalls.clear();
    closeCalls.clear();
    inputLines.clear();
    inputLineIndex = 0;
    openedStream = reinterpret_cast<PCAIHistoryStream *>(0x12345678);
    openSucceeds = true;
    allocatedObjectIndex = 0;
    for (ConAIObject &object : allocatedObjects) {
        Seed(object);
    }
}

} // namespace

int main() {
    static_assert(sizeof(ConAIComponent) == 0x314);

    ConAIComponent component{};
    ConAIObject firstItems[2];
    ConAIObject secondItems[2];
    void *fakeVtable[1] = {reinterpret_cast<void *>(&RecordDestroy)};
    ResetGlobals();

    Seed(component);
    for (ConAIObject &item : firstItems) {
        Seed(item);
        item.vtablePointer = fakeVtable;
    }
    for (ConAIObject &item : secondItems) {
        Seed(item);
        item.vtablePointer = fakeVtable;
    }
    firstItems[0].field50 = 1.0f;
    firstItems[0].field54 = 2.0f;
    firstItems[0].field5C = 1.0f;
    firstItems[0].field60 = 1.0f;
    secondItems[0].field50 = 3.0f;
    secondItems[0].field54 = 4.0f;
    component.fieldF0 = 1;
    component.field174 = 2;
    LinkList(component.fieldF4, firstItems, 1);
    LinkList(component.field178, secondItems, 2);

    Check(component.fieldF4.field6C == &firstItems[0], "the NONE fixture links its first-list item before calling 0x005FB930");
    Check(component.field178.field6C == &secondItems[0], "the NONE fixture links its first second-list item before calling 0x005FB930");
    Check(component.LoadPlan005FB930("NONE", 100, 80, 10.0f, 20.0f, 30.0f) == 1, "0x005FB930 returns one for a NONE plan");
    CheckNoPlan(component, "0x005FB930 stores the NONE plan name", "NONE");
    Check(destroyCalls.size() == 3, "a NONE plan clears one first-list item and both second-list items");
    if (destroyCalls.size() == 3) {
        Check(destroyCalls[0].object == &firstItems[0] && destroyCalls[1].object == &secondItems[0] && destroyCalls[2].object == &secondItems[1],
              "a NONE plan destroys the first-list item before both second-list items");
        Check(destroyCalls[0].flags == kDeletingFlags && destroyCalls[1].flags == kDeletingFlags && destroyCalls[2].flags == kDeletingFlags,
              "a NONE plan passes flags value one to every destroying virtual call");
    }
    Check(component.fieldF0 == 0 && component.field174 == 0, "a NONE plan clears both list counts");
    Check(component.fieldF4.field6C == &component.fieldF4 && component.fieldF4.field70 == &component.fieldF4,
          "a NONE plan resets both first-list sentinel links");
    Check(component.field178.field6C == &component.field178 && component.field178.field70 == &component.field178,
          "a NONE plan resets both second-list sentinel links");
    Check(scanCalls.empty(), "a NONE plan parses no plan row");

    ResetGlobals();
    component = ConAIComponent{};
    InitializeEmptyComponent(component);
    Check(component.LoadPlan005FB930("", 100, 80, 10.0f, 20.0f, 30.0f) == 1, "0x005FB930 returns one for an empty plan");
    CheckNoPlan(component, "0x005FB930 replaces an empty plan name with NULL", "NULL");

    ResetGlobals();
    component = ConAIComponent{};
    InitializeEmptyComponent(component);
    openSucceeds = false;
    Check(component.LoadPlan005FB930("missing.plan", 100, 80, 10.0f, 20.0f, 30.0f) == 0,
          "0x005FB930 returns zero when the plan stream cannot be opened");
    Check(component.field308 == 100 && component.field30C == 80 && component.field2FC == 10.0f && component.field300 == 20.0f &&
              component.field304 == 30.0f,
          "a failed open still configures the plan bounds");
    Check(std::strcmp(component.field1F8, "missing.plan") == 0, "a failed open retains the copied plan name");
    Check(static_cast<std::uint8_t>(component.field1F8[0x3F]) == kSeed, "a failed open leaves the byte after the copied plan-name span unchanged");
    Check(historyCalls.size() == 1, "a failed open logs the loading message once");
    Check(historyCalls[0].identity == static_cast<AIObjectIdentity *>(&component),
          "a failed open passes the ConAI component itself to history logging");
    CheckContains(historyCalls, 0, kLoadingMessage, "missing.plan", "the loading history record passes the original plan name");
    Check(formatCalls.size() == 1 && formatCalls[0].format == "%s" && formatCalls[0].value == "missing.plan",
          "0x005FB930 formats the copied plan name with %s");
    Check(openCalls.size() == 1 && openCalls[0].path == "missing.plan" && openCalls[0].mode == "r",
          "0x005FB930 opens the copied plan name in read mode");
    Check(readCalls.empty() && closeCalls.empty() && scanCalls.empty(), "a failed open reads, scans, and closes nothing");
    Check(allocationCalls.empty(), "a failed open allocates no item");
    Check(findTextCalls.empty() && textPathCalls.empty(), "a failed open checks no .tmp suffix and removes no file");

    ResetGlobals();
    component = ConAIComponent{};
    InitializeEmptyComponent(component);
    inputLines = {
        "  // leading-space comment",
        "1.0 2.0 3.0 999.0 4.0 5.0 77 House",
        "1.0 2.0 7.0 888.0 8.0 9.0 78 Duplicate",
        "5.0 6.0 7.0 888.0 8.0 9.0 88 Town",
    };
    Check(component.LoadPlan005FB930("site.tmp", 100, 80, 10.0f, 20.0f, 30.0f) == 1, "0x005FB930 returns one after consuming a plan stream");

    Check(historyCalls.size() == 1, "a loaded plan logs the loading message once");
    Check(historyCalls[0].identity == static_cast<AIObjectIdentity *>(&component),
          "a loaded plan passes the ConAI component itself to history logging");
    CheckContains(historyCalls, 0, kLoadingMessage, "site.tmp", "the loaded plan history record passes the original plan name");
    Check(formatCalls.size() == 1 && formatCalls[0].format == "%s" && formatCalls[0].value == "site.tmp",
          "a loaded plan formats the copied name through %s");
    Check(openCalls.size() == 1 && openCalls[0].path == "site.tmp" && openCalls[0].mode == "r", "a loaded plan opens the copied name in read mode");
    Check(readCalls.size() == 5, "0x005FB930 reads all four lines and receives one end-of-stream result");
    Check(scanCalls.size() == 7, "0x005FB930 prefix-scans every line and row-scans the three non-comment lines");
    std::size_t scanIndex = 0;
    for (std::size_t lineIndex = 0; lineIndex < inputLines.size(); ++lineIndex) {
        Check(scanIndex < scanCalls.size(), "0x005FB930 records a prefix scan for every input line");
        if (scanIndex >= scanCalls.size()) {
            break;
        }
        Check(scanCalls[scanIndex].format == kTwoCharactersFormat, "0x005FB930 prefix-scans every input line with \" %c%c\"");
        Check(scanCalls[scanIndex].text == inputLines[lineIndex], "0x005FB930 prefix-scans each complete input line");
        ++scanIndex;
        if (lineIndex == 0) {
            continue;
        }
        Check(scanIndex < scanCalls.size(), "0x005FB930 records a row scan for every non-comment line");
        if (scanIndex >= scanCalls.size()) {
            break;
        }
        Check(scanCalls[scanIndex].format == kRowFormat, "0x005FB930 row-scans every non-comment line");
        Check(scanCalls[scanIndex].text == inputLines[lineIndex], "0x005FB930 keeps each row text paired with its prefix scan");
        ++scanIndex;
    }
    Check(closeCalls.size() == 1 && closeCalls[0] == openedStream, "0x005FB930 closes the opened plan stream once");
    Check(findTextCalls.size() == 1 && findTextCalls[0].text == "site.tmp" && findTextCalls[0].needle == ".tmp",
          "0x005FB930 searches the copied plan name for .tmp");
    Check(textPathCalls.size() == 1 && textPathCalls[0] == std::string("site.tmp"),
          "0x005FB930 passes the copied name to path method 0x006146B8 for a .tmp plan");
    Check(allocationCalls.size() == 2 && allocationCalls[0] == 0x80 && allocationCalls[1] == 0x80,
          "0x005FB930 allocates two 0x80-byte objects and suppresses the duplicate row");

    ConAIObject &first = allocatedObjects[0];
    ConAIObject &second = allocatedObjects[1];
    Check(first.field50 == 11.0f, "0x005FB930 adds +0x2FC to the first parsed float before construction");
    Check(first.field54 == 22.0f, "0x005FB930 adds +0x300 to the second parsed float before construction");
    Check(first.field58 == 33.0f, "0x005FB930 adds +0x304 to the third parsed float before construction");
    Check(first.field5C == 999.0f, "0x005FB930 stores the fourth parsed float unchanged at +0x5C");
    Check(first.field60 == 4.0f, "0x005FB930 stores the fifth parsed float at +0x60");
    Check(first.field64 == 5.0f, "0x005FB930 stores the sixth parsed float at +0x64");
    Check(first.field04 == 77, "0x005FB930 stores the parsed identifier at +0x04");
    Check(std::strcmp(first.field10, "House") == 0, "0x005FB930 stores the parsed row name in the item text field");
    Check(second.field50 == 15.0f && second.field54 == 26.0f && second.field58 == 37.0f && second.field5C == 888.0f && second.field60 == 8.0f &&
              second.field64 == 9.0f && second.field04 == 88 && std::strcmp(second.field10, "Town") == 0,
          "0x005FB930 constructs the non-duplicate row with the same field transformation");
    Check(static_cast<std::uint8_t>(component.field1F8[0x3F]) == kSeed, "a loaded plan leaves the byte after the copied plan-name span unchanged");
    Check(component.fieldF0 == 2, "0x005FB930 appends two retained items and increments the first-list count twice");
    Check(component.fieldF4.field6C == &first && component.fieldF4.field70 == &second,
          "0x005FB930 links the first retained item at the head and the last at the tail");
    Check(first.field6C == &second && first.field70 == &component.fieldF4 && second.field6C == &component.fieldF4 && second.field70 == &first,
          "0x005FB930 appends retained items to the first-list ring");
    Check(component.field174 == 0 && component.field178.field6C == &component.field178 && component.field178.field70 == &component.field178,
          "loading a plan leaves the cleared second list unchanged");
    Check(copyCalls.size() >= 3, "0x005FB930 copies the plan name and both constructed item names");

    return 0;
}
