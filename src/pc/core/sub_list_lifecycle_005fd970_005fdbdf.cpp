// Readable 1.0c image target range:
//   0x005FD970 through 0x005FDBDF
//
// 0x005FD970 is a 32-bit x86 thiscall initializer with three four-byte stack
// arguments. It stores -1 at +0x18 and +0x1C, clears the byte at +0x3D,
// installs vtable 0x00649908, and calls 0x005FDA30 with its first two
// arguments only when its third argument is nonzero.
//
// 0x005FD9D0 is a 32-bit x86 thiscall initializer with two four-byte stack
// arguments. It makes the same three state writes, installs vtable
// 0x00649908, and calls 0x005FDB90 with its first argument only when its
// second argument is nonzero.
//
// 0x005FD9B0 is the deleting destructor in vtable slot 0 at 0x00649908. It
// calls 0x005FDA00, honors only bit zero of its flags argument, optionally
// calls 0x006137BE, and returns this.
//
// 0x005FDA00 is the scalar teardown helper. It installs vtable 0x00649908,
// calls 0x005FDE90 and then 0x005FDF10 with argument zero, and if the pointer
// at +0x34 is non-null it invokes that object's first vtable slot with flags
// value one and clears +0x34.
//
// The PlayStation 2 corpus maps this family to SubList initializers
// func_0013B710 and func_0013B740, the deleting destructor around
// func_0013B770, and the shared teardown used by func_0013B820. The PC vtable
// places 0x005FDE90 and 0x005FDF10 at slots 21 and 22, matching that teardown
// order. All PC method and field names remain observational. 0x005FDA30 and
// 0x005FDB90 are recovered below as the streaming and non-streaming setup
// methods. Byte-equivalence verification is still pending.

#include "sub_list.h"

namespace {

constexpr std::int32_t kUnsetValue = -1;
constexpr std::uint32_t kDeletingFlagBit = 1U;
constexpr std::uint32_t kItemDeletingFlags = 1U;

} // namespace

SubList *SubList::Construct005FD970(void *argument04, void *argument08, std::uint32_t argument00C) {
    m_field18 = kUnsetValue;
    m_field1C = kUnsetValue;
    m_field3D = 0;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x00649908);

    if (argument00C != 0) {
        StreamSetup005FDA30(argument04, argument08);
    }

    return this;
}

SubList *SubList::Construct005FD9D0(void *argument04, std::uint32_t argument008) {
    m_field18 = kUnsetValue;
    m_field1C = kUnsetValue;
    m_field3D = 0;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x00649908);

    if (argument008 != 0) {
        PlayerSetup005FDB90(argument04);
    }

    return this;
}

void SubList::Teardown005FDA00() {
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x00649908);
    CallSubListField10Method_005FDE90(this, nullptr);
    CallSubListField14Method_005FDF10(this, nullptr);

    if (m_field34 != nullptr) {
        CallSubListItemDeletingDestroy(m_field34, kItemDeletingFlags);
        m_field34 = nullptr;
    }
}

SubList *SubList::DeletingDestroy005FD9B0(std::uint32_t deletingFlags) {
    Teardown005FDA00();

    if ((deletingFlags & kDeletingFlagBit) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

// 0x005FDA30 is the streaming initializer called by 0x005FD970. Its first
// argument is presently unread by the retail routine. Its second argument is
// the serialization context consumed by 0x00542850, 0x00601510, 0x004D13A0,
// and the context-reference chain used to resolve +0x30. Virtual slot 3 also
// receives that serialization context.
// The retail slot-3 callable is 0x005FDBE0. Two streamed dwords at +0x10 and +0x14
// use -1 as an explicit null marker, while all other streamed values are kept.
//
// 0x005FDB90 is the non-streaming initializer called by 0x005FD9D0. It stores
// the single argument at +0x08, clears the in-memory fields it owns, obtains
// +0x34 from virtual slot 3, and leaves +0x18 and +0x1C unchanged so the
// constructor's -1 sentinels survive.
int SubList::StreamSetup005FDA30(void *argument04, void *argument08) {
    PCSubListStreamContext *serializationContext = reinterpret_cast<PCSubListStreamContext *>(argument08);

    m_field4_short = 0;
    m_field8 = reinterpret_cast<WorldContainer *>(serializationContext);
    m_field34 = reinterpret_cast<ListItem *>(CallSubListCreateSubList_005FDBE0(this, serializationContext));

    ReadGuardedBytes_00542850(serializationContext, &m_fieldC, sizeof(m_fieldC));

    std::int32_t field10 = 0;
    std::int32_t field14 = 0;
    ReadGuardedBytes_00542850(serializationContext, &field10, sizeof(field10));
    m_field10 = field10 == -1 ? 0 : field10;
    ReadGuardedBytes_00542850(serializationContext, &field14, sizeof(field14));
    m_field14 = field14 == -1 ? 0 : field14;

    ReadGuardedBytes_00542850(serializationContext, &m_field18, sizeof(m_field18));
    ReadGuardedBytes_00542850(serializationContext, &m_field1C, sizeof(m_field1C));
    ReadGuardedBytes_00542850(serializationContext, &m_field20, sizeof(m_field20));
    ReadGuardedBytes_00542850(serializationContext, &m_field24, sizeof(m_field24));
    ReadGuardedBytes_00542850(serializationContext, &m_field28, sizeof(m_field28));
    ReadGuardedBytes_00542850(serializationContext, &m_field2C, sizeof(m_field2C));

    // Retail compares the dwords at 0x0066B0F8 and 0x00649968 as floats. In
    // this image they are 11.76f and 9.92f, so the +0x3D guarded read runs.
    constexpr float kField3DComparisonLeft = 11.76f;
    constexpr float kField3DComparisonRight = 9.92f;
    if (kField3DComparisonLeft > kField3DComparisonRight) {
        ReadGuardedBytes_00542850(serializationContext, &m_field3D, sizeof(m_field3D));
    } else {
        m_field3D = 0;
    }

    std::int16_t field30Index = -1;
    ReadGuardedBytes_00542850(serializationContext, &field30Index, sizeof(field30Index));
    if (field30Index == -1) {
        m_field30 = nullptr;
    } else {
        PCSubListWorld *world = reinterpret_cast<PCSubListWorld *>(serializationContext->worldAt08);
        PCSubListEntityGroup *entityGroup = reinterpret_cast<PCSubListEntityGroup *>(world->entityGroupsAtFC);
        m_field30 = entityGroup->entitiesAt04[field30Index];
    }

    ReadGuardedBytes_00542850(serializationContext, &m_field3C, sizeof(m_field3C));
    LoadSubListItems_00601510(m_field34, serializationContext);

    std::uint16_t field38Index = 0;
    ReadGuardedBytes_00542850(serializationContext, &field38Index, sizeof(field38Index));
    m_field38 = ResolveEntityByIndex_004D13A0(serializationContext, field38Index);

    return 1;
}

int SubList::PlayerSetup005FDB90(void *argument04) {
    m_field4_short = 0;
    m_field8 = reinterpret_cast<WorldContainer *>(argument04);
    m_fieldC = 0;
    m_field10 = 0;
    m_field14 = 0;
    m_field20 = 0;
    m_field24 = 0;
    m_field28 = 0;
    m_field2C = 0;
    m_field30 = nullptr;
    m_field34 = reinterpret_cast<ListItem *>(CallSubListCreateSubList_005FDBE0(this, argument04));
    m_field38 = nullptr;
    m_field3C = 0;
    m_field3D = 0;

    return 1;
}