// Readable 1.0c image target range:
//   0x005FDBE0 through 0x005FDDDF
//
// 0x005FDBE0 is virtual slot 3. It is a 32-bit x86 thiscall method with one
// four-byte stack argument, but that argument is unread by the retail routine.
// The routine allocates twelve bytes through 0x006137B0. On success it invokes
// collection constructor 0x006014B0 with the newly allocated object in ECX and
// that observed constructor installs vtable 0x0064A140.
// this SubList's +0x08 field as its stack argument, then returns the allocation
// through `RET 4` at 0x005FDC2D. A failed allocation returns null without
// invoking the constructor through `RET 4` at 0x005FDC41.
//
// 0x005FDC50 repairs the two possibly serialized references at +0x10 and
// +0x14. A non-null field is passed to resolver 0x004D1380 with +0x08 in ECX.
// The result replaces the field. A non-null result also supplies the dword at
// its +0x04 to +0x18 or +0x1C. A null input or null result skips only that
// identifier update and leaves the corresponding identifier field unchanged.
// If +0x34 is non-null, the method tail-transfers to 0x00601580 to refresh
// every linked item. A null +0x34 performs no collection call.
//
// 0x005FDCA0 serializes this object through transfer helper 0x00542AA0. It
// emits +0x04 as two bytes, +0x0C as one byte, then each reference's stored
// identifier: +0x10 and +0x14 each contribute four bytes and use -1 for null,
// while +0x30 and +0x38 each contribute two bytes from object offsets +0x02
// and +0x72 respectively and use -1 for null. Six raw dwords at +0x18,
// +0x1C, +0x20, +0x24, +0x28, and +0x2C and bytes +0x3D and +0x3C are also
// transferred in that retail order. Unlike 0x005FDC50, this method calls
// 0x006015A0 with +0x34 unconditionally; 0x006015A0 emits each linked item and
// then a two-byte zero terminator before control returns for the +0x38
// identifier transfer.
//
// 0x005FDDD0 is a one-instruction thiscall getter that loads the signed
// 16-bit value at +0x04 into AX and returns.
//
// All method and field names remain observational. Byte-equivalence verification is still pending.

#include "sub_list.h"

namespace {

constexpr std::uint32_t kCollectionSize = 0x0C;
constexpr std::uint32_t kMissingReference = 0xFFFFFFFFu;
constexpr std::uint32_t kReferenceIdentifierTransferSize = 2;

struct PCSubListReferencedObject {
    unsigned char padding04[4];
    std::uint32_t identifier;
};

struct PCSubListField30Reference {
    unsigned char padding02[2];
    std::uint16_t identifier;
};

struct PCSubListField38Reference {
    unsigned char padding72[0x72];
    std::uint16_t identifier;
};

void *PointerFromIntegerField(int fieldValue) {
    return reinterpret_cast<void *>(static_cast<std::uintptr_t>(fieldValue));
}

int IntegerFieldFromPointer(void *pointer) {
    return static_cast<int>(reinterpret_cast<std::uintptr_t>(pointer));
}

} // namespace

void *SubList::CreateSubList_005FDBE0(void *) {
    void *collection = AllocateMemory_006137B0(kCollectionSize);

    if (collection == nullptr) {
        return nullptr;
    }

    ConstructSubListCollection_006014B0(collection, m_field8);
    return collection;
}

void SubList::ResolveReferencesAndRefreshItems_005FDC50() {
    if (m_field10 != 0) {
        void *serializedReference = PointerFromIntegerField(m_field10);
        void *resolvedReference = ResolveReferencedObject_004D1380(m_field8, serializedReference);
        m_field10 = IntegerFieldFromPointer(resolvedReference);

        if (resolvedReference != nullptr) {
            auto *referencedObject = static_cast<PCSubListReferencedObject *>(resolvedReference);
            m_field18 = static_cast<int>(referencedObject->identifier);
        }
    }

    if (m_field14 != 0) {
        void *serializedReference = PointerFromIntegerField(m_field14);
        void *resolvedReference = ResolveReferencedObject_004D1380(m_field8, serializedReference);
        m_field14 = IntegerFieldFromPointer(resolvedReference);

        if (resolvedReference != nullptr) {
            auto *referencedObject = static_cast<PCSubListReferencedObject *>(resolvedReference);
            m_field1C = static_cast<int>(referencedObject->identifier);
        }
    }

    if (m_field34 != nullptr) {
        IterateSubListCollection_00601580(m_field34);
    }
}

void SubList::Serialize_005FDCA0(void *serializer) {
    const auto serializationToken = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(serializer));

    TransferSerializationData_00542AA0(serializationToken, &m_field4_short, sizeof(m_field4_short));
    TransferSerializationData_00542AA0(serializationToken, &m_fieldC, sizeof(m_fieldC));

    std::uint32_t field10Identifier = kMissingReference;
    if (m_field10 != 0) {
        auto *referencedObject = static_cast<PCSubListReferencedObject *>(PointerFromIntegerField(m_field10));
        field10Identifier = referencedObject->identifier;
    }
    TransferSerializationData_00542AA0(serializationToken, &field10Identifier, sizeof(field10Identifier));

    std::uint32_t field14Identifier = kMissingReference;
    if (m_field14 != 0) {
        auto *referencedObject = static_cast<PCSubListReferencedObject *>(PointerFromIntegerField(m_field14));
        field14Identifier = referencedObject->identifier;
    }
    TransferSerializationData_00542AA0(serializationToken, &field14Identifier, sizeof(field14Identifier));

    TransferSerializationData_00542AA0(serializationToken, &m_field18, sizeof(m_field18));
    TransferSerializationData_00542AA0(serializationToken, &m_field1C, sizeof(m_field1C));
    TransferSerializationData_00542AA0(serializationToken, &m_field20, sizeof(m_field20));
    TransferSerializationData_00542AA0(serializationToken, &m_field24, sizeof(m_field24));
    TransferSerializationData_00542AA0(serializationToken, &m_field28, sizeof(m_field28));
    TransferSerializationData_00542AA0(serializationToken, &m_field2C, sizeof(m_field2C));
    TransferSerializationData_00542AA0(serializationToken, &m_field3D, sizeof(m_field3D));

    std::uint32_t field30Identifier = kMissingReference;
    if (m_field30 != nullptr) {
        auto *referencedObject = static_cast<PCSubListField30Reference *>(m_field30);
        field30Identifier = 0;
        *reinterpret_cast<std::uint16_t *>(&field30Identifier) = referencedObject->identifier;
    }
    TransferSerializationData_00542AA0(serializationToken, &field30Identifier, kReferenceIdentifierTransferSize);
    TransferSerializationData_00542AA0(serializationToken, &m_field3C, sizeof(m_field3C));

    SerializeSubListCollection_006015A0(m_field34, serializationToken);

    std::uint32_t field38Identifier = kMissingReference;
    if (m_field38 != nullptr) {
        auto *referencedObject = static_cast<PCSubListField38Reference *>(m_field38);
        field38Identifier = 0;
        *reinterpret_cast<std::uint16_t *>(&field38Identifier) = referencedObject->identifier;
    }
    TransferSerializationData_00542AA0(serializationToken, &field38Identifier, kReferenceIdentifierTransferSize);
}

short SubList::GetField4LowWord_005FDDD0() {
    return m_field4_short;
}