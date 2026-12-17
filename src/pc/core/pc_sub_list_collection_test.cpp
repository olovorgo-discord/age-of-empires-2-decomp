// Native behavior coverage for 0x005FDBE0, 0x005FDC50, 0x005FDCA0, and
// 0x005FDDD0.

#include "sub_list.h"

#include "pc_sub_list_test_virtuals.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kFill = 0xA5;

struct Collection {
    void *vtable;
    void *context;
    void *firstLink;
};

struct SerializedReference {
    unsigned char padding04[4];
    std::uint32_t identifier;
};

struct Field30Reference {
    unsigned char padding02[2];
    std::uint16_t identifier;
};

struct Field38Reference {
    unsigned char padding72[0x72];
    std::uint16_t identifier;
};

struct Event {
    std::string kind;
    void *argument04;
    void *argument08;
    std::uint32_t size;
    std::uintptr_t value;
};

std::vector<Event> events;
Collection collectionStorage{};
void *collection = &collectionStorage;
bool allocateNextObject = false;
std::uint32_t requestedAllocationSize = 0;
void *firstSerializedReference = nullptr;
void *secondSerializedReference = nullptr;
void *firstResolvedReference = nullptr;
void *secondResolvedReference = nullptr;

void Record(const std::string &kind, void *argument04 = nullptr, void *argument08 = nullptr, std::uint32_t size = 0, std::uintptr_t value = 0) {
    events.push_back({kind, argument04, argument08, size, value});
}

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void Seed(SubList &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kFill);
}

void ResetFixture() {
    events.clear();
    collectionStorage = {};
    allocateNextObject = false;
    requestedAllocationSize = 0;
    firstSerializedReference = nullptr;
    secondSerializedReference = nullptr;
    firstResolvedReference = nullptr;
    secondResolvedReference = nullptr;
}

bool EventIs(const Event &event, const char *kind, void *argument04 = nullptr, void *argument08 = nullptr, std::uint32_t size = 0,
             std::uintptr_t value = 0) {
    return event.kind == kind && event.argument04 == argument04 && event.argument08 == argument08 && event.size == size && event.value == value;
}

std::uintptr_t ReadLittleEndian(const void *source, std::uint32_t size) {
    const auto *bytes = static_cast<const unsigned char *>(source);
    std::uintptr_t value = 0;
    for (std::uint32_t index = 0; index < size; ++index) {
        value |= static_cast<std::uintptr_t>(bytes[index]) << (index * 8);
    }
    return value;
}

} // namespace

extern "C" {

void *AllocateMemory_006137B0(std::uint32_t size) {
    requestedAllocationSize = size;
    Record("allocate", reinterpret_cast<void *>(static_cast<std::uintptr_t>(size)));
    return allocateNextObject ? nullptr : collection;
}

void ConstructSubListCollection_006014B0(void *collectionToConstruct, void *context) {
    Record("constructCollection", collectionToConstruct, context);
    auto *constructedCollection = static_cast<Collection *>(collectionToConstruct);
    constructedCollection->vtable = reinterpret_cast<void *>(0x0064A140);
    constructedCollection->context = context;
    constructedCollection->firstLink = nullptr;
}

void IterateSubListCollection_00601580(ListItem *list) {
    Record("iterateCollection", list);
}

void SerializeSubListCollection_006015A0(ListItem *list, std::uint32_t serializer) {
    Record("serializeCollection", list, reinterpret_cast<void *>(static_cast<std::uintptr_t>(serializer)));
    std::uint16_t collectionTerminator = 0;
    TransferSerializationData_00542AA0(serializer, &collectionTerminator, sizeof(collectionTerminator));
}

void *ResolveReferencedObject_004D1380(void *context, void *reference) {
    Record("resolveReference", context, reference);

    if (reference == firstSerializedReference) {
        return firstResolvedReference;
    }
    if (reference == secondSerializedReference) {
        return secondResolvedReference;
    }
    return nullptr;
}

void TransferSerializationData_00542AA0(std::uint32_t serializer, const void *source, std::uint32_t size) {
    Check(source != nullptr, "0x005FDCA0 passes a non-null serialization source");
    Check(serializer == 0x3210, "0x005FDCA0 passes its serializer to 0x00542AA0");
    const std::uintptr_t value = ReadLittleEndian(source, size);
    Record("transfer", const_cast<void *>(source), reinterpret_cast<void *>(static_cast<std::uintptr_t>(serializer)), size, value);
}

} // extern "C"

int main() {
    static_assert(offsetof(SerializedReference, identifier) == 0x4);
    static_assert(offsetof(Field30Reference, identifier) == 0x2);
    static_assert(offsetof(Field38Reference, identifier) == 0x72);
    static_assert(offsetof(SubList, m_field4_short) == 0x4);
    static_assert(offsetof(SubList, m_field10) == 0x10);
    static_assert(offsetof(SubList, m_field14) == 0x14);
    static_assert(offsetof(SubList, m_field18) == 0x18);
    static_assert(offsetof(SubList, m_field1C) == 0x1C);
    static_assert(offsetof(SubList, m_field30) == 0x30);
    static_assert(offsetof(SubList, m_field34) == 0x34);
    static_assert(offsetof(SubList, m_field38) == 0x38);
    static_assert(offsetof(SubList, m_field3C) == 0x3C);
    static_assert(offsetof(SubList, m_field3D) == 0x3D);

    ResetFixture();
    SubList object{};
    Seed(object);
    int callerArgumentValue = 0x77;
    int contextValue = 0x88;
    int oldHeadValue = 0x99;
    void *callerArgument = &callerArgumentValue;
    void *creationContext = &contextValue;
    collectionStorage.vtable = reinterpret_cast<void *>(0x12345678);
    collectionStorage.firstLink = &oldHeadValue;
    object.m_field8 = reinterpret_cast<WorldContainer *>(creationContext);

    Check(object.CreateSubList_005FDBE0(callerArgument) == collection, "0x005FDBE0 returns the newly allocated collection");
    Check(requestedAllocationSize == 12, "0x005FDBE0 allocates twelve bytes");
    Check(events.size() == 2, "0x005FDBE0 allocates and constructs on success");
    Check(EventIs(events[0], "allocate", reinterpret_cast<void *>(12)), "0x005FDBE0 requests a twelve-byte object");
    Check(EventIs(events[1], "constructCollection", collection, creationContext),
          "0x005FDBE0 constructs the collection with +0x08, not its stack argument");
    Check(collectionStorage.vtable == reinterpret_cast<void *>(0x0064A140), "0x006014B0 installs collection vtable 0x0064A140");
    Check(collectionStorage.context == creationContext, "0x006014B0 observes the context passed by 0x005FDBE0");
    Check(collectionStorage.firstLink == nullptr, "0x006014B0 clears the collection head at +0x08");

    ResetFixture();
    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(creationContext);
    allocateNextObject = true;
    Check(object.CreateSubList_005FDBE0(callerArgument) == nullptr, "0x005FDBE0 propagates allocation failure");
    Check(requestedAllocationSize == 12, "0x005FDBE0 still requests twelve bytes on the failure path");
    Check(events.size() == 1, "0x005FDBE0 does not construct a null allocation");

    ResetFixture();
    SerializedReference firstReference{};
    firstReference.identifier = 0x111;
    SerializedReference secondReference{};
    secondReference.identifier = 0x222;
    firstSerializedReference = &firstReference;
    secondSerializedReference = &secondReference;
    firstResolvedReference = &firstReference;
    secondResolvedReference = nullptr;
    Seed(object);
    object.m_field8 = reinterpret_cast<WorldContainer *>(creationContext);
    object.m_field10 = static_cast<int>(reinterpret_cast<std::uintptr_t>(firstSerializedReference));
    object.m_field14 = static_cast<int>(reinterpret_cast<std::uintptr_t>(secondSerializedReference));
    object.m_field18 = 0xAAAA;
    object.m_field1C = 0xBBBB;
    object.m_field34 = reinterpret_cast<ListItem *>(collection);

    object.ResolveReferencesAndRefreshItems_005FDC50();
    Check(object.m_field10 == static_cast<int>(reinterpret_cast<std::uintptr_t>(firstResolvedReference)),
          "0x005FDC50 stores the resolved first reference at +0x10");
    Check(object.m_field18 == 0x111, "0x005FDC50 reads the first resolved object's +0x04 identifier");
    Check(object.m_field14 == 0, "0x005FDC50 clears +0x14 when reference resolution returns null");
    Check(object.m_field1C == 0xBBBB, "0x005FDC50 leaves +0x1C unchanged after a failed resolution");
    Check(events.size() == 3, "0x005FDC50 resolves two references and refreshes one collection");
    Check(EventIs(events[0], "resolveReference", creationContext, firstSerializedReference) &&
              EventIs(events[1], "resolveReference", creationContext, secondSerializedReference),
          "0x005FDC50 resolves both references with +0x08 in thiscall context");
    Check(EventIs(events[2], "iterateCollection", collection), "0x005FDC50 refreshes a non-null +0x34 collection");

    ResetFixture();
    Seed(object);
    object.m_field10 = 0;
    object.m_field14 = 0;
    object.m_field34 = nullptr;
    object.ResolveReferencesAndRefreshItems_005FDC50();
    Check(events.empty(), "0x005FDC50 skips both resolver and collection calls for null references");

    ResetFixture();
    Field30Reference field30Reference{};
    field30Reference.identifier = 0x3344;
    Field38Reference field38Reference{};
    field38Reference.identifier = 0x5566;
    Seed(object);
    object.m_field4_short = 0x1234;
    object.m_fieldC = 0x5A;
    object.m_field10 = static_cast<int>(reinterpret_cast<std::uintptr_t>(&firstReference));
    object.m_field14 = 0;
    object.m_field18 = 0x1001;
    object.m_field1C = 0x1002;
    object.m_field20 = 0x1003;
    object.m_field24 = 0x1004;
    object.m_field28 = 0x1005;
    object.m_field2C = 0x1006;
    object.m_field3D = 0x5B;
    object.m_field30 = &field30Reference;
    object.m_field3C = 0x5C;
    object.m_field34 = reinterpret_cast<ListItem *>(collection);
    object.m_field38 = &field38Reference;
    constexpr std::uint32_t serializer = 0x3210;

    object.Serialize_005FDCA0(reinterpret_cast<void *>(static_cast<std::uintptr_t>(serializer)));

    Check(events.size() == 16, "0x005FDCA0 performs fourteen direct transfers, one collection call, and one collection terminator");
    const std::size_t serializeCollectionIndex = 13;
    const std::size_t collectionTerminatorIndex = 14;
    Check(events[serializeCollectionIndex].kind == "serializeCollection" && events[serializeCollectionIndex].argument04 == collection &&
              events[serializeCollectionIndex].argument08 == reinterpret_cast<void *>(static_cast<std::uintptr_t>(serializer)),
          "0x005FDCA0 serializes the collection after thirteen direct transfers");
    Check(events[collectionTerminatorIndex].kind == "transfer" &&
              events[collectionTerminatorIndex].argument08 == reinterpret_cast<void *>(static_cast<std::uintptr_t>(serializer)) &&
              events[collectionTerminatorIndex].size == 2 && events[collectionTerminatorIndex].value == 0,
          "0x006015A0 emits a two-byte zero collection terminator");
    Check(events.back().kind == "transfer" && events.back().size == 2 && events.back().value == 0x5566,
          "0x005FDCA0 emits the +0x38 reference identifier after collection serialization");

    const std::vector<std::pair<std::uint32_t, std::uintptr_t> > expectedDirectTransfers = {
        {2, 0x1234}, {1, 0x5A},   {4, 0x111},  {4, 0xFFFFFFFFu}, {4, 0x1001}, {4, 0x1002}, {4, 0x1003},
        {4, 0x1004}, {4, 0x1005}, {4, 0x1006}, {1, 0x5B},        {2, 0x3344}, {1, 0x5C},
    };
    Check(expectedDirectTransfers.size() == serializeCollectionIndex, "0x005FDCA0 has thirteen direct transfers before collection serialization");
    for (std::size_t index = 0; index < expectedDirectTransfers.size(); ++index) {
        Check(events[index].kind == "transfer" && events[index].size == expectedDirectTransfers[index].first &&
                  events[index].value == expectedDirectTransfers[index].second,
              "0x005FDCA0 emits the direct transfers in retail order");
    }

    Seed(object);
    object.m_field4_short = 0x6789;
    Check(object.GetField4LowWord_005FDDD0() == 0x6789, "0x005FDDD0 returns the signed 16-bit field at +0x04");

    std::cout << "PASS: SubList collection at 0x005FDBE0 through 0x005FDDD0\n";
    return 0;
}
