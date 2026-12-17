// Readable 1.0c image target ranges
//   0x005FC0C0 through 0x005FC30F
//   0x005FD640 through 0x005FD84F
//
// The first range contains the ConAI list cleanup routines, the derived
// ConAIObject constructors and destructors, the two-field comparison, and the
// accessors and mutators for the derived fields at +0x74 through +0x7C. The
// second range contains the base-object lifecycle used by those derived
// methods. The intervening 0x005FC310 through 0x005FD63F bytes belong to other
// AI callables and are not part of this source.
//
// Callable inventory:
//   0x005FC0C0  ConAIComponent::DestroyFirstList005FC0C0
//   0x005FC110  ConAIComponent::DestroySecondList005FC110
//   0x005FC160  ConAIObject::Construct005FC160
//   0x005FC190  ConAIObject::DeletingDestroy005FC190
//   0x005FC1B0  ConAIObject::Construct005FC1B0
//   0x005FC210  ConAIObject::ConstructCopy005FC210
//   0x005FC250  ConAIObject::ScalarDestroy005FC250
//   0x005FC270  ConAIObject::AreFieldsEqual005FC270
//   0x005FC2A0  ConAIObject::GetField7C_005FC2A0
//   0x005FC2B0  ConAIObject::SetField74_005FC2B0
//   0x005FC2C0  ConAIObject::SetField78_005FC2C0
//   0x005FC2D0  ConAIObject::IncrementField7C_005FC2D0
//   0x005FC2E0  ConAIObject::DecrementField7C_005FC2E0
//   0x005FC300  ConAIObject::SetField7C_005FC300
//   0x005FD640  ConAIObject::Construct005FD640
//   0x005FD6A0  ConAIObject::DeletingDestroy005FD6A0
//   0x005FD6C0  ConAIObject::Construct005FD6C0
//   0x005FD730  ConAIObject::ConstructCopy005FD730
//   0x005FD7B0  ConAIObject::ScalarDestroy005FD7B0
//   0x005FD7C0  ConAIObject::GetText005FD7C0
//   0x005FD7D0  ConAIObject::GetField50_005FD7D0
//   0x005FD7E0  ConAIObject::GetField54_005FD7E0
//   0x005FD7F0  ConAIObject::GetField58_005FD7F0
//   0x005FD800  ConAIObject::GetField5C_005FD800
//   0x005FD810  ConAIObject::GetField60_005FD810
//   0x005FD820  ConAIObject::GetField64_005FD820
//   0x005FD830  ConAIObject::GetField68_005FD830
//   0x005FD840  ConAIObject::SetField50_005FD840
//
//
// 0x005FD640 initializes the three identifier fields at +0x04 through +0x0C to
// -1, clears the six floating-point fields at +0x50 through +0x64 and the
// field at +0x68, installs base vtable 0x00649804, and writes only the first
// terminator byte of the 0x40-byte text buffer at +0x10. It leaves +0x6C
// through +0x7C unchanged.
//
// 0x005FD6C0 is the parameterized base constructor. It receives the three
// identifier values, a text pointer, and six floating-point values. It calls
// bounded-text helper 0x00614D60 with count 0x3F, stores the six values at
// +0x50 through +0x64, clears +0x68, and installs base vtable 0x00649804. It
// does not initialize the derived fields at +0x6C through +0x7C.
//
// 0x005FD730 copies the base fields from a source object, including the
// NUL-terminated text at +0x10, and installs base vtable 0x00649804. It does
// not copy the derived fields at +0x6C through +0x7C.
//
// 0x005FD7B0 is the base scalar destructor. It installs base vtable
// 0x00649804 and performs no other mutation. 0x005FD6A0 is the base deleting
// destructor; it calls 0x005FD7B0, honors only bit zero of its flags argument,
// and passes the object to free-memory helper 0x006137BE when that bit is set.
//
// 0x005FC160 calls base constructor 0x005FD640, installs derived vtable
// 0x006495A0, and clears the two list pointers at +0x6C and +0x70 and the
// three value fields at +0x74, +0x78, and +0x7C.
//
// 0x005FC1B0 calls base constructor 0x005FD6C0. Its explicit argument order is
// six floating-point values, then the identifier stored at +0x04, then the
// text pointer. The identifiers at +0x08 and +0x0C are fixed to -1 by this
// method. It then installs derived vtable 0x006495A0 and clears the five
// derived fields.
//
// 0x005FC210 calls base copy constructor 0x005FD730, clears both list pointers
// at +0x6C and +0x70, copies the three value fields at +0x74 through +0x7C
// from the source, and installs derived vtable 0x006495A0.
//
// 0x005FC250 installs derived vtable 0x006495A0, clears both list pointers,
// and tail-transfers to base scalar destructor 0x005FD7B0. The final observed
// vtable is therefore base vtable 0x00649804. 0x005FC190 is the derived
// deleting destructor and follows the same bit-zero free rule as
// 0x005FD6A0.
//
// 0x005FC270 compares the floating-point fields at +0x50 and +0x54 and returns
// true only when both comparisons succeed. The remaining accessors and
// mutators in this source return or store the indicated base or derived field
// without changing any other field.
//
// 0x005FC0C0 destroys the first list. It begins at the sentinel's oldest link
// at +0x6C, calls each object's first vtable slot with one stack argument and
// flags value one, follows each object's older-to-newer link at +0x6C, and
// stops at either the sentinel or a null link. It then resets both sentinel
// links to the inline object at +0xF4 and clears the signed count at +0xF0.
// It does not inspect the count before traversing.
//
// 0x005FC110 applies the same traversal and reset behavior to the second list
// and its inline object at +0x178, but it first tests the signed count at
// +0x174 and returns immediately when that count is zero. Any nonzero count,
// including a negative count, selects the traversal path.
//
// The class and positional field names remain observational. This image has no
// usable RTTI or exported C++ symbol for this family. Byte-equivalence
// verification is still pending.

#include "conai.h"

#include <cstring>

namespace aoe2::pc {

namespace {

constexpr std::uint32_t kConAIBaseObjectVtable = 0x00649804;
constexpr std::uint32_t kConAIDerivedObjectVtable = 0x006495A0;
constexpr std::uint32_t kConAIIdentifierDefaultValue = 0xFFFFFFFFu;
constexpr std::uint32_t kConAITextCopyLength = 0x3F;
constexpr std::uint32_t kConAIDeletingFlagBit = 1U;

// The retail virtual cleanup call passes the object in ECX, pushes one flags
// argument, and calls the first vtable slot. A three-argument __fastcall
// function pointer reproduces that ABI on MSVC x86: the first argument lands
// in ECX, the unused second argument lands in EDX, and the third argument is
// the stack word cleaned by the thiscall callee.
using ConAIVirtualDestroy = void(__fastcall *)(ConAIObject *, std::uintptr_t, std::uint32_t);

void InvokeFirstVirtualDestroy(ConAIObject *object, std::uint32_t flags) {
    void **vtable = static_cast<void **>(object->vtablePointer);
    auto destroy = reinterpret_cast<ConAIVirtualDestroy>(vtable[0]);
    destroy(object, 0, flags);
}

void DestroyConAIList(ConAIObject &sentinel, std::int32_t *count) {
    ConAIObject *current = static_cast<ConAIObject *>(sentinel.field6C);
    while (current != &sentinel && current != nullptr) {
        ConAIObject *next = static_cast<ConAIObject *>(current->field6C);
        InvokeFirstVirtualDestroy(current, 1);
        current = next;
    }

    sentinel.field6C = &sentinel;
    sentinel.field70 = &sentinel;
    *count = 0;
}

} // namespace

ConAIObject *ConAIObject::Construct005FD640() {
    field04 = kConAIIdentifierDefaultValue;
    field08 = kConAIIdentifierDefaultValue;
    field0C = kConAIIdentifierDefaultValue;
    field50 = 0.0f;
    field54 = 0.0f;
    field58 = 0.0f;
    field5C = 0.0f;
    field60 = 0.0f;
    field64 = 0.0f;
    field68 = 0;
    vtablePointer = reinterpret_cast<void *>(kConAIBaseObjectVtable);
    field10[0] = '\0';

    return this;
}

ConAIObject *ConAIObject::DeletingDestroy005FD6A0(std::uint32_t deletingFlags) {
    ScalarDestroy005FD7B0();

    if ((deletingFlags & kConAIDeletingFlagBit) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

ConAIObject *ConAIObject::Construct005FD6C0(std::uint32_t newField04, std::uint32_t newField08, std::uint32_t newField0C, const char *text,
                                            float newField50, float newField54, float newField58, float newField5C, float newField60,
                                            float newField64) {
    field04 = newField04;
    field08 = newField08;
    field0C = newField0C;
    field50 = newField50;
    field54 = newField54;
    field58 = newField58;
    field5C = newField5C;
    field60 = newField60;
    field64 = newField64;
    field68 = 0;
    vtablePointer = reinterpret_cast<void *>(kConAIBaseObjectVtable);
    CopyBoundedText_00614D60(field10, text, kConAITextCopyLength);

    return this;
}

ConAIObject *ConAIObject::ConstructCopy005FD730(const ConAIObject *source) {
    field04 = source->field04;
    field08 = source->field08;
    field0C = source->field0C;
    field50 = source->field50;
    field54 = source->field54;
    field58 = source->field58;
    field5C = source->field5C;
    field60 = source->field60;
    field64 = source->field64;
    field68 = source->field68;
    vtablePointer = reinterpret_cast<void *>(kConAIBaseObjectVtable);
    std::strcpy(field10, source->field10);

    return this;
}

void ConAIObject::ScalarDestroy005FD7B0() {
    vtablePointer = reinterpret_cast<void *>(kConAIBaseObjectVtable);
}

char *ConAIObject::GetText005FD7C0() {
    return field10;
}

float ConAIObject::GetField50_005FD7D0() {
    return field50;
}

float ConAIObject::GetField54_005FD7E0() {
    return field54;
}

float ConAIObject::GetField58_005FD7F0() {
    return field58;
}

float ConAIObject::GetField5C_005FD800() {
    return field5C;
}

float ConAIObject::GetField60_005FD810() {
    return field60;
}

float ConAIObject::GetField64_005FD820() {
    return field64;
}

std::uint32_t ConAIObject::GetField68_005FD830() {
    return field68;
}

void ConAIObject::SetField50_005FD840(float value) {
    field50 = value;
}

ConAIObject *ConAIObject::Construct005FC160() {
    Construct005FD640();

    vtablePointer = reinterpret_cast<void *>(kConAIDerivedObjectVtable);
    field6C = nullptr;
    field70 = nullptr;
    field74 = 0;
    field78 = 0;
    field7C = 0;

    return this;
}

ConAIObject *ConAIObject::DeletingDestroy005FC190(std::uint32_t deletingFlags) {
    ScalarDestroy005FC250();

    if ((deletingFlags & kConAIDeletingFlagBit) != 0) {
        FreeMemory_006137BE(this);
    }

    return this;
}

ConAIObject *ConAIObject::Construct005FC1B0(float newField50, float newField54, float newField58, float newField5C, float newField60,
                                            float newField64, std::uint32_t newField04, const char *text) {
    Construct005FD6C0(newField04, kConAIIdentifierDefaultValue, kConAIIdentifierDefaultValue, text, newField50, newField54, newField58, newField5C,
                      newField60, newField64);

    vtablePointer = reinterpret_cast<void *>(kConAIDerivedObjectVtable);
    field6C = nullptr;
    field70 = nullptr;
    field74 = 0;
    field78 = 0;
    field7C = 0;

    return this;
}

ConAIObject *ConAIObject::ConstructCopy005FC210(const ConAIObject *source) {
    ConstructCopy005FD730(source);

    field6C = nullptr;
    field70 = nullptr;
    field74 = source->field74;
    field78 = source->field78;
    field7C = source->field7C;
    vtablePointer = reinterpret_cast<void *>(kConAIDerivedObjectVtable);

    return this;
}

void ConAIObject::ScalarDestroy005FC250() {
    vtablePointer = reinterpret_cast<void *>(kConAIDerivedObjectVtable);
    field6C = nullptr;
    field70 = nullptr;

    ScalarDestroy005FD7B0();
}

bool ConAIObject::AreFieldsEqual005FC270(const ConAIObject &left, const ConAIObject &right) {
    return left.field50 == right.field50 && left.field54 == right.field54;
}

std::uint32_t ConAIObject::GetField7C_005FC2A0() {
    return field7C;
}

void ConAIObject::SetField74_005FC2B0(std::uint32_t value) {
    field74 = value;
}

void ConAIObject::SetField78_005FC2C0(std::uint32_t value) {
    field78 = value;
}

void ConAIObject::IncrementField7C_005FC2D0() {
    ++field7C;
}

void ConAIObject::DecrementField7C_005FC2E0() {
    --field7C;
    if ((field7C & 0x80000000U) != 0) {
        field7C = 0;
    }
}

void ConAIObject::SetField7C_005FC300(std::uint32_t value) {
    field7C = value;
}

void ConAIComponent::DestroyFirstList005FC0C0() {
    DestroyConAIList(fieldF4, &fieldF0);
}

void ConAIComponent::DestroySecondList005FC110() {
    if (field174 == 0) {
        return;
    }

    DestroyConAIList(field178, &field174);
}

// The class and positional field names remain observational. This image has no
// usable RTTI or exported C++ symbol for this family.
// Byte-equivalence verification is still pending.

} // namespace aoe2::pc
