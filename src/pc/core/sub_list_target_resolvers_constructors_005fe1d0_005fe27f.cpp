// Readable 1.0c image target range:
//   0x005FE1D0 through 0x005FE27F
//
// 0x005FE1D0 and 0x005FE1F0 are the PC counterparts of PlayStation 2
// func_0013C470 and func_0013C4B0. Each tests its signed identifier at +0x18
// or +0x1C. A negative value returns null without a resolver call. A
// non-negative value follows this lookup chain:
// SubList +0x08, pointer at context +0x0C, pointer at that object +0x8C,
// then resolver 0x00411460 with the identifier.
//
// 0x005FE210 passes its first argument as constructor argument one, its
// second argument as constructor argument two, and setup one to master
// constructor 0x005FD970. It then installs derived vtable 0x006499EC and
// stores 0x0C at +0x04.
//
// 0x005FE240 passes its first argument to player constructor 0x005FD9D0 and
// enables setup. It stores argument two at +0x30, argument four at +0x24,
// installs vtable 0x006499EC, stores 0x0C at +0x04, stores argument three at
// +0x20, and stores argument five at +0x28.
//
// CallSubListConstruct005FD970 and CallSubListConstruct005FD9D0 are native
// calling adapters for the two recovered direct calls. They are test and
// reconstruction boundaries, not inferred retail symbol names. No synthetic
// null guard is added to the lookup context chain. Byte-equivalence verification is still pending.

#include "sub_list.h"

namespace {

void *ResolveStoredTarget(WorldContainer *contextField, std::int32_t identifier) {
    if (identifier < 0) {
        return nullptr;
    }

    auto *context = reinterpret_cast<PCSubListStreamContext *>(contextField);
    auto *resolverSource = reinterpret_cast<PCSubListResolverSource *>(context->entitySourceAt0C);
    return ResolveTargetById_00411460(resolverSource->lookupContextAt8C, identifier);
}

} // namespace

void *SubList::ResolveField18Target_005FE1D0() {
    return ResolveStoredTarget(m_field8, m_field18);
}

void *SubList::ResolveField1CTarget_005FE1F0() {
    return ResolveStoredTarget(m_field8, m_field1C);
}

SubList *SubList::ConstructDerivedSubList_005FE210(void *argument04, void *argument08) {
    CallSubListConstruct005FD970(this, argument04, argument08, 1);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x006499EC);
    m_field4_short = 0x0C;
    return this;
}

SubList *SubList::ConstructDerivedParameterSubList_005FE240(void *argument04, std::uint32_t argument008, std::uint32_t argument00C,
                                                            std::uint32_t argument010, std::uint32_t argument014) {
    CallSubListConstruct005FD9D0(this, argument04, 1);
    m_field30 = reinterpret_cast<void *>(static_cast<std::uintptr_t>(argument008));
    m_field24 = static_cast<std::int32_t>(argument010);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x006499EC);
    m_field4_short = 0x0C;
    m_field20 = static_cast<std::int32_t>(argument00C);
    m_field28 = static_cast<std::int32_t>(argument014);
    return this;
}