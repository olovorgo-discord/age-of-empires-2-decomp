// Native behavior coverage for 0x005FE1D0, 0x005FE1F0, 0x005FE210, and
// 0x005FE240.

#include "sub_list.h"

#include "pc_sub_list_test_virtuals.h"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {

constexpr int kMismatch = 2;
constexpr std::uint8_t kFill = 0xA5;
constexpr std::uintptr_t kDerivedVtable = 0x006499EC;

struct ResolverEvent {
    void *lookupContext;
    std::int32_t identifier;
};

struct ConstructEvent {
    SubList *self;
    void *argument04;
    void *argument08;
    std::uint32_t argument00C;
};

std::vector<ResolverEvent> resolverEvents;
std::vector<ConstructEvent> constructEvents;
void *resolvedTarget = nullptr;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void Seed(SubList &object) {
    std::fill(reinterpret_cast<std::uint8_t *>(&object), reinterpret_cast<std::uint8_t *>(&object) + sizeof(object), kFill);
}

void SeedResolver(SubList &object, PCSubListStreamContext &context, PCSubListResolverSource &resolverSource, int &lookupContextValue) {
    resolverSource.lookupContextAt8C = &lookupContextValue;
    context.entitySourceAt0C = &resolverSource;
    object.m_field8 = reinterpret_cast<WorldContainer *>(&context);
    resolverEvents.clear();
    constructEvents.clear();
}

void CheckResolverCall(std::size_t index, void *lookupContext, std::int32_t identifier, const char *what) {
    Check(index < resolverEvents.size(), what);
    Check(resolverEvents[index].lookupContext == lookupContext && resolverEvents[index].identifier == identifier, what);
}

void CheckDerivedVtableAndType(SubList &object, const char *vtableWhat, const char *typeWhat) {
    Check(reinterpret_cast<std::uintptr_t>(*reinterpret_cast<void **>(&object)) == kDerivedVtable, vtableWhat);
    Check(object.m_field4_short == 0x0C, typeWhat);
}

} // namespace

extern "C" {

void *ResolveTargetById_00411460(void *lookupContext, std::int32_t identifier) {
    resolverEvents.push_back({lookupContext, identifier});
    return resolvedTarget;
}

void CallSubListConstruct005FD970(SubList *self, void *argument04, void *argument08, std::uint32_t argument00C) {
    constructEvents.push_back({self, argument04, argument08, argument00C});
}

void CallSubListConstruct005FD9D0(SubList *self, void *argument04, std::uint32_t argument008) {
    constructEvents.push_back({self, argument04, reinterpret_cast<void *>(static_cast<std::uintptr_t>(argument008)), 0});
}

} // extern "C"

int main() {
    static_assert(offsetof(PCSubListResolverSource, lookupContextAt8C) == 0x8C);
    static_assert(offsetof(SubList, m_field18) == 0x18);
    static_assert(offsetof(SubList, m_field1C) == 0x1C);
    static_assert(offsetof(SubList, m_field20) == 0x20);
    static_assert(offsetof(SubList, m_field24) == 0x24);
    static_assert(offsetof(SubList, m_field28) == 0x28);
    static_assert(offsetof(SubList, m_field30) == 0x30);

    SubList object;
    PCSubListStreamContext context;
    PCSubListResolverSource resolverSource;
    int lookupContextValue = 0x321;
    void *lookupContext = &lookupContextValue;
    Seed(object);
    SeedResolver(object, context, resolverSource, lookupContextValue);
    resolvedTarget = nullptr;

    object.m_field18 = -1;
    Check(object.ResolveField18Target_005FE1D0() == nullptr, "0x005FE1D0 returns null for a negative +0x18 identifier");
    Check(resolverEvents.empty(), "0x005FE1D0 makes no resolver call for a negative identifier");

    object.m_field18 = 0;
    resolvedTarget = &lookupContextValue;
    Check(object.ResolveField18Target_005FE1D0() == resolvedTarget, "0x005FE1D0 returns the resolver result for identifier zero");
    Check(resolverEvents.size() == 1, "0x005FE1D0 resolves identifier zero through 0x00411460");
    CheckResolverCall(0, lookupContext, 0, "0x005FE1D0 follows context +0x08, context +0x0C, and source +0x8C");

    resolverEvents.clear();
    object.m_field18 = 0x765;
    resolvedTarget = &resolverSource;
    Check(object.ResolveField18Target_005FE1D0() == resolvedTarget, "0x005FE1D0 returns a positive resolver result");
    Check(resolverEvents.size() == 1, "0x005FE1D0 resolves one positive identifier");
    CheckResolverCall(0, lookupContext, 0x765, "0x005FE1D0 passes +0x18 to 0x00411460");

    Seed(object);
    SeedResolver(object, context, resolverSource, lookupContextValue);
    resolvedTarget = nullptr;
    object.m_field1C = -1;
    Check(object.ResolveField1CTarget_005FE1F0() == nullptr, "0x005FE1F0 returns null for a negative +0x1C identifier");
    Check(resolverEvents.empty(), "0x005FE1F0 makes no resolver call for a negative identifier");

    object.m_field1C = 0;
    resolvedTarget = &lookupContextValue;
    Check(object.ResolveField1CTarget_005FE1F0() == resolvedTarget, "0x005FE1F0 returns the resolver result for identifier zero");
    Check(resolverEvents.size() == 1, "0x005FE1F0 resolves identifier zero through 0x00411460");
    CheckResolverCall(0, lookupContext, 0, "0x005FE1F0 follows the same lookup context chain as 0x005FE1D0");

    resolverEvents.clear();
    object.m_field1C = 0x9AB;
    resolvedTarget = &resolverSource;
    Check(object.ResolveField1CTarget_005FE1F0() == resolvedTarget, "0x005FE1F0 returns a positive resolver result");
    Check(resolverEvents.size() == 1, "0x005FE1F0 resolves one positive identifier");
    CheckResolverCall(0, lookupContext, 0x9AB, "0x005FE1F0 passes +0x1C to 0x00411460");

    Seed(object);
    constructEvents.clear();
    int masterFirstArgument = 0x11;
    void *masterFirst = &masterFirstArgument;
    int masterSecondArgument = 0x22;
    void *masterSecond = &masterSecondArgument;
    Check(object.ConstructDerivedSubList_005FE210(masterFirst, masterSecond) == &object, "0x005FE210 returns the derived SubList object");
    Check(constructEvents.size() == 1, "0x005FE210 calls the master SubList constructor once");
    Check(constructEvents[0].self == &object && constructEvents[0].argument04 == masterFirst && constructEvents[0].argument08 == masterSecond &&
              constructEvents[0].argument00C == 1,
          "0x005FE210 passes both arguments to the master constructor and enables setup");
    CheckDerivedVtableAndType(object, "0x005FE210 installs derived vtable 0x006499EC", "0x005FE210 stores 0x0C at +0x04");

    Seed(object);
    constructEvents.clear();
    void *parameterContext = &lookupContextValue;
    constexpr std::uint32_t argument008 = 0x12345678u;
    constexpr std::uint32_t argument00C = 0xAAAAAAAAu;
    constexpr std::uint32_t argument010 = 0xBBBBBBBBu;
    constexpr std::uint32_t argument014 = 0xCCCCCCCCu;
    Check(object.ConstructDerivedParameterSubList_005FE240(parameterContext, argument008, argument00C, argument010, argument014) == &object,
          "0x005FE240 returns the derived SubList object");
    Check(constructEvents.size() == 1, "0x005FE240 calls the player SubList constructor once");
    Check(constructEvents[0].self == &object && constructEvents[0].argument04 == parameterContext &&
              constructEvents[0].argument08 == reinterpret_cast<void *>(static_cast<std::uintptr_t>(1)) && constructEvents[0].argument00C == 0,
          "0x005FE240 passes its first argument and setup one to the player constructor");
    Check(reinterpret_cast<std::uintptr_t>(object.m_field30) == argument008, "0x005FE240 stores argument two at +0x30");
    Check(static_cast<std::uint32_t>(object.m_field20) == argument00C, "0x005FE240 stores argument three at +0x20");
    Check(static_cast<std::uint32_t>(object.m_field24) == argument010, "0x005FE240 stores argument four at +0x24");
    Check(static_cast<std::uint32_t>(object.m_field28) == argument014, "0x005FE240 stores argument five at +0x28");
    CheckDerivedVtableAndType(object, "0x005FE240 installs derived vtable 0x006499EC", "0x005FE240 stores 0x0C at +0x04");

    std::cout << "PASS: SubList target resolvers and derived constructors at 0x005FE1D0 through 0x005FE27F\n";
    return 0;
}