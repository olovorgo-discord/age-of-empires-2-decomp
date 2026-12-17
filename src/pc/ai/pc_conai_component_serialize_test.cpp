// Native behavior coverage for 0x005FB450 through 0x005FB92F.
// Retail transfer helper: 0x00542AA0.

#include "conai.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using aoe2::pc::ConAIComponent;
using aoe2::pc::ConAIObject;

namespace {

constexpr int kMismatch = 2;
constexpr std::uint32_t kSerializer = 0x12345678;
constexpr std::uint8_t kSeed = 0xA5;
constexpr std::uint32_t kGetMethod00553EA0 = 0x00553EA0;
constexpr std::uint32_t kGetMethod00439380 = 0x00439380;
constexpr std::uint32_t kGetMethod005812D0 = 0x005812D0;
constexpr std::uint32_t kGetMethod005FD4D0 = 0x005FD4D0;
constexpr std::uint32_t kGetMethod005629D0 = 0x005629D0;

struct SerializerCall {
    std::uint32_t serializer;
    const void *source;
    std::uint32_t size;
    std::vector<std::uint8_t> bytes;
};

struct GetterCall {
    std::uint32_t method;
    ConAIObject *object;
};

std::vector<SerializerCall> serializerCalls;
std::vector<GetterCall> getterCalls;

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

void RecordTransfer(std::uint32_t serializer, const void *source, std::uint32_t size) {
    const auto *bytes = static_cast<const std::uint8_t *>(source);
    serializerCalls.push_back({serializer, source, size, std::vector<std::uint8_t>(bytes, bytes + size)});
}

void CheckCall(std::size_t index, std::uint32_t serializer, std::uint32_t size) {
    Check(index < serializerCalls.size(), "serializer call count reaches every expected transfer");
    if (index >= serializerCalls.size()) {
        return;
    }

    const SerializerCall &call = serializerCalls[index];
    Check(call.serializer == serializer, "serializer transfer receives the serializer value");
    Check(call.size == size, "serializer transfer receives the expected byte count");
    Check(call.bytes.size() == size, "serializer transfer records the complete source byte range");
}

void CheckValue(std::size_t index, std::uint32_t expected, const void *expectedSource = nullptr) {
    CheckCall(index, kSerializer, sizeof(std::uint32_t));

    const SerializerCall &call = serializerCalls[index];
    std::uint32_t actual = 0;
    std::memcpy(&actual, call.bytes.data(), sizeof(actual));
    Check(actual == expected, "serializer transfer records the expected four-byte value");

    if (expectedSource != nullptr) {
        Check(call.source == expectedSource, "serializer transfer reads the expected object field");
    }
}

void CheckFloat(std::size_t index, float expected, const void *expectedSource = nullptr) {
    CheckCall(index, kSerializer, sizeof(float));

    const SerializerCall &call = serializerCalls[index];
    float actual = 0.0f;
    std::memcpy(&actual, call.bytes.data(), sizeof(actual));
    Check(actual == expected, "serializer transfer records the expected float value");

    if (expectedSource != nullptr) {
        Check(call.source == expectedSource, "serializer transfer reads the expected float field");
    }
}

void CheckText(std::size_t index, const char *expected) {
    const std::size_t expectedSize = std::strlen(expected);
    const bool matchingSize = index < serializerCalls.size() && serializerCalls[index].size == expectedSize;
    CheckCall(index, kSerializer, static_cast<std::uint32_t>(expectedSize));

    const SerializerCall &call = serializerCalls[index];
    const bool matchingBytes = std::memcmp(call.bytes.data(), expected, expectedSize) == 0;
    if (!matchingSize || !matchingBytes) {
        std::cerr << "text transfer " << index << ": actual size " << call.size << ", expected size " << expectedSize << ", bytes '"
                  << std::string(reinterpret_cast<const char *>(call.bytes.data()), call.size) << "'\n";
    }
    Check(matchingSize && matchingBytes, "serializer transfer records the text without its terminator");
}

void InitializeNode(ConAIObject &node, const char *name, std::uint32_t fieldBase, float floatBase, std::uint32_t integerBase) {
    Seed(node);
    std::strcpy(node.field10, name);
    node.field04 = fieldBase;
    node.field08 = fieldBase + 1;
    node.field0C = fieldBase + 2;
    node.field50 = floatBase + 1.0f;
    node.field54 = floatBase + 2.0f;
    node.field58 = floatBase + 3.0f;
    node.field5C = floatBase + 4.0f;
    node.field60 = floatBase + 5.0f;
    node.field64 = floatBase + 6.0f;
    node.field68 = integerBase;
    node.field74 = integerBase + 1;
    node.field78 = integerBase + 2;
    node.field7C = integerBase + 3;
}

void LinkList(ConAIObject &sentinel, ConAIObject *items, std::size_t itemCount) {
    sentinel.field6C = itemCount == 0 ? &sentinel : &items[0];
    sentinel.field70 = itemCount == 0 ? &sentinel : &items[itemCount - 1];

    for (std::size_t index = 0; index < itemCount; ++index) {
        items[index].field6C = index + 1 == itemCount ? &sentinel : &items[index + 1];
        items[index].field70 = index == 0 ? &sentinel : &items[index - 1];
    }
}

void CheckNodeTransfers(std::size_t &index, const ConAIObject &node) {
    const std::size_t nameLength = std::strlen(node.field10);
    CheckValue(index++, static_cast<std::uint32_t>(nameLength));
    CheckText(index++, node.field10);
    CheckValue(index++, node.field04);
    CheckValue(index++, node.field08);
    CheckValue(index++, node.field0C);
    CheckFloat(index++, node.field50);
    CheckFloat(index++, node.field54);
    CheckFloat(index++, node.field58);
    CheckFloat(index++, node.field5C);
    CheckFloat(index++, node.field60);
    CheckFloat(index++, node.field64);
    CheckValue(index++, node.field68);
    CheckValue(index++, node.field74);
    CheckValue(index++, node.field78);
    CheckValue(index++, node.field7C);
}

} // namespace

extern "C" {

void TransferSerializationData_00542AA0(std::uint32_t serializer, const void *source, std::uint32_t size) {
    RecordTransfer(serializer, source, size);
}

void FreeMemory_006137BE(void *pointer) {
    (void)pointer;
}

char *CopyBoundedText_00614D60(char *destination, const char *source, std::uint32_t count) {
    (void)source;
    (void)count;
    return destination;
}

std::uint32_t CallConAIObjectGetter00553EA0(ConAIObject *object) {
    getterCalls.push_back({kGetMethod00553EA0, object});
    return object->field04;
}

std::uint32_t CallConAIObjectGetter00439380(ConAIObject *object) {
    getterCalls.push_back({kGetMethod00439380, object});
    return object->field08;
}

std::uint32_t CallConAIObjectGetter005812D0(ConAIObject *object) {
    getterCalls.push_back({kGetMethod005812D0, object});
    return object->field0C;
}

std::uint32_t CallConAIObjectGetter005FD4D0(ConAIObject *object) {
    getterCalls.push_back({kGetMethod005FD4D0, object});
    return object->field74;
}

std::uint32_t CallConAIObjectGetter005629D0(ConAIObject *object) {
    getterCalls.push_back({kGetMethod005629D0, object});
    return object->field78;
}

} // extern "C"

int main() {
    static_assert(sizeof(ConAIComponent) == 0x314);
    static_assert(offsetof(ConAIComponent, fieldF0) == 0x0F0);
    static_assert(offsetof(ConAIComponent, field174) == 0x174);

    ConAIComponent component{};
    Seed(component);
    std::vector<ConAIObject> firstItems(3);
    std::vector<ConAIObject> secondItems(2);

    InitializeNode(firstItems[0], "First-A", 0x1001, 0.0f, 0x2001);
    InitializeNode(firstItems[1], "First-B", 0x1011, 10.0f, 0x2011);
    InitializeNode(firstItems[2], "First-C", 0x1021, 20.0f, 0x2021);
    InitializeNode(secondItems[0], "Second-D", 0x3001, 30.0f, 0x4001);
    InitializeNode(secondItems[1], "Second-E", 0x3011, 40.0f, 0x4011);

    component.fieldF0 = 2;
    component.field174 = 0;
    std::strcpy(component.field1F8, "ConAI-PC");
    component.field2FC = 1.0f;
    component.field300 = 2.0f;
    component.field304 = 3.0f;
    component.field308 = 0x3101;
    component.field30C = 0x3102;
    LinkList(component.fieldF4, firstItems.data(), firstItems.size());
    LinkList(component.field178, secondItems.data(), secondItems.size());

    const ConAIComponent componentBefore = component;
    const std::vector<ConAIObject> firstItemsBefore = firstItems;
    const std::vector<ConAIObject> secondItemsBefore = secondItems;

    const std::uint32_t result = component.Serialize005FB450(kSerializer);

    Check(result == 1, "0x005FB450 returns one");
    Check(std::memcmp(&component, &componentBefore, sizeof(component)) == 0, "0x005FB450 does not mutate the component");
    Check(std::memcmp(firstItems.data(), firstItemsBefore.data(), firstItems.size() * sizeof(ConAIObject)) == 0,
          "0x005FB450 does not mutate first-list items");
    Check(std::memcmp(secondItems.data(), secondItemsBefore.data(), secondItems.size() * sizeof(ConAIObject)) == 0,
          "0x005FB450 does not mutate second-list items");

    std::size_t index = 0;
    CheckValue(index++, component.fieldF0, &component.fieldF0);
    CheckValue(index++, static_cast<std::uint32_t>(std::strlen(component.field1F8)));
    CheckText(index++, component.field1F8);
    CheckFloat(index++, component.field2FC, &component.field2FC);
    CheckFloat(index++, component.field300, &component.field300);
    CheckFloat(index++, component.field304, &component.field304);
    CheckValue(index++, component.field308, &component.field308);
    CheckValue(index++, component.field30C, &component.field30C);

    for (const ConAIObject &node : firstItems) {
        CheckNodeTransfers(index, node);
    }

    CheckValue(index++, component.field174, &component.field174);

    for (const ConAIObject &node : secondItems) {
        CheckNodeTransfers(index, node);
    }

    Check(index == serializerCalls.size(), "0x005FB450 emits eight component transfers, one second-list count, and fifteen transfers per item");
    Check(serializerCalls.size() == 84, "0x005FB450 emits 84 total transfers for this fixture");
    Check(getterCalls.size() == 25, "0x005FB450 invokes the five external item getters once per list item");

    std::size_t getterIndex = 0;
    const std::pair<std::uint32_t, ConAIObject *> expectedGetterOrder[] = {
        {kGetMethod00553EA0, &firstItems[0]},  {kGetMethod00439380, &firstItems[0]},  {kGetMethod005812D0, &firstItems[0]},
        {kGetMethod005FD4D0, &firstItems[0]},  {kGetMethod005629D0, &firstItems[0]},  {kGetMethod00553EA0, &firstItems[1]},
        {kGetMethod00439380, &firstItems[1]},  {kGetMethod005812D0, &firstItems[1]},  {kGetMethod005FD4D0, &firstItems[1]},
        {kGetMethod005629D0, &firstItems[1]},  {kGetMethod00553EA0, &firstItems[2]},  {kGetMethod00439380, &firstItems[2]},
        {kGetMethod005812D0, &firstItems[2]},  {kGetMethod005FD4D0, &firstItems[2]},  {kGetMethod005629D0, &firstItems[2]},
        {kGetMethod00553EA0, &secondItems[0]}, {kGetMethod00439380, &secondItems[0]}, {kGetMethod005812D0, &secondItems[0]},
        {kGetMethod005FD4D0, &secondItems[0]}, {kGetMethod005629D0, &secondItems[0]}, {kGetMethod00553EA0, &secondItems[1]},
        {kGetMethod00439380, &secondItems[1]}, {kGetMethod005812D0, &secondItems[1]}, {kGetMethod005FD4D0, &secondItems[1]},
        {kGetMethod005629D0, &secondItems[1]},
    };

    for (const auto &expected : expectedGetterOrder) {
        Check(getterIndex < getterCalls.size(), "0x005FB450 emits every expected external getter call");
        if (getterIndex < getterCalls.size()) {
            Check(getterCalls[getterIndex].method == expected.first, "0x005FB450 preserves external getter order");
            Check(getterCalls[getterIndex].object == expected.second, "0x005FB450 passes the current list item to every external getter");
        }
        ++getterIndex;
    }

    return 0;
}