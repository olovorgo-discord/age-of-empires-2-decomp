// Readable 1.0c image target range:
//   0x005FE2D0 through 0x005FE47F
//
// 0x005FE2D0 is the action setter at derived SubList vtable slot +0x5C. It
// first clears the collection at +0x34 through 0x006015E0, then stores the
// low-byte action at +0x0C. Action 2 is Wait and invokes context slot +0x40
// with the context object and world +0x18. Actions 4 and 11 are Goto and Move.
// They resolve a coordinate context through global +0x424, owner +0x74, and
// 0x0057EE00, optionally transform +0x20 and +0x24 through 0x0057B7E0,
// allocate a 0x44-byte object, construct it through 0x005FFCA0, add it
// through 0x00601C20, and set its +0x3C byte to one through 0x005FE1C0.
// Allocation failure recursively sets Wait through vtable slot +0x5C.
//
// 0x005FFCA0 is a thiscall constructor with six stack arguments and
// RET 0x18. It calls 0x005FD9D0 with the context and setup one, installs
// vtable 0x00649E90, stores type one at +0x04, and receives the context, the
// three positional dwords, the constant 0.3f, and either master +0x34 or world
// +0x18. It stores arguments two through four at +0x20, +0x24, and +0x28,
// argument five at +0x40, and argument six at +0x38.
// Byte-equivalence verification is still pending.

#include "sub_list.h"

#include "../ui/one_button_tech_tree.h"

namespace {

constexpr std::uint8_t kWait = 2;
constexpr std::uint8_t kGoto = 4;
constexpr std::uint8_t kMove = 11;
constexpr std::uint8_t kConstructedField3C = 1;
constexpr std::uint32_t kActionObjectSize = 0x44;
constexpr float kConstructorField40 = 0.3f;

} // namespace

extern "C" aoe2::pc::TechnologyTreeStateObject *TechnologyTreeStatePointer_007912A0;

void SubList::SetAction_005FE2D0(std::uint8_t action) {
    CallSubListCollectionClear_006015E0(m_field34);
    m_fieldC = action;

    auto *context = reinterpret_cast<PCSubListStreamContext *>(m_field8);
    auto *world = reinterpret_cast<PCSubListWorld *>(context->worldAt08);

    if (action == kWait) {
        CallSubListContextObjectSlot40(context, world->field18);
        return;
    }

    if (action != kGoto && action != kMove) {
        return;
    }

    auto *lookupOwner = reinterpret_cast<PCSubListLookupOwner *>(TechnologyTreeStatePointer_007912A0->lookupOwner424);
    void *lookup = CallSubListCoordinateLookup_0057EE00(lookupOwner->lookupContextAt74, world);

    float transformedX = m_field20_float;
    float transformedY = m_field24_float;
    if (lookup != nullptr) {
        const bool transformed = CallSubListCoordinateTransform_0057B7E0(lookup, context->field38Bits, context->field3CBits, m_field20, m_field24,
                                                                         &transformedX, &transformedY);
        if (transformed) {
            m_field20_float = transformedX;
            m_field24_float = transformedY;
        }
    }

    void *memory = AllocateMemory_006137B0(kActionObjectSize);
    SubList *constructed = nullptr;
    if (memory != nullptr) {
        void *field38 = nullptr;
        if (m_field30 != nullptr) {
            field38 = *reinterpret_cast<void **>(static_cast<std::uint8_t *>(m_field30) + 0x34);
        } else {
            field38 = world->field18;
        }

        constructed = reinterpret_cast<SubList *>(
            CallSubListActionConstructor_005FFCA0(memory, context, m_field20, m_field24, m_field28, kConstructorField40, field38));
    }

    if (constructed == nullptr) {
        CallSubListSetAction_005FE2D0(this, kWait);
        return;
    }

    CallSubListCollectionAdd_00601C20(m_field34, constructed);
    constructed->SetField3C_005FE1C0(kConstructedField3C);
}
