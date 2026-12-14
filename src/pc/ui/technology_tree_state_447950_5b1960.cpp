// Readable 1.0c image target ranges:
//   0x00447950 through 0x00447956
//   0x0058F550 through 0x0058F5A3
//   0x005D92E0 through 0x005D92EE
//   0x005EAE80 through 0x005EAE88
//   0x005EAE90 through 0x005EAE98
//   0x005E7380 through 0x005E73B5
//   0x005E7450 through 0x005E7493
//   0x005B1960 through 0x005B1A43
//
// The catalog getter at 0x00447950 returns the dword at state +0x12AC. The
// catalog search at 0x0058F550 bounds its first argument by +0x08, loads a
// per-group entry-array pointer from +0x0C, loads a signed count from +0x10,
// and scans 0x0C-byte entries. It compares a dword at entry +0x00 and bytes
// at +0x08, +0x09, and +0x0A, returning the found index or -1.
//
// 0x005D92E0 returns one only when query object +0x1E3C equals four.
// 0x005EAE80 and 0x005EAE90 return the bytes at state +0x9B1 and +0x9B2.
// 0x005E7380 returns zero when state +0x1E0 equals seven. It then treats its
// stack argument as a force flag; when that flag is zero and +0x9B2 is zero it
// also returns zero. Otherwise it calls 0x005D92E0 on the object at +0x1B8.
//
// 0x005E7450 calls 0x005E7380 with force value one, stores that result at
// +0xB44, and returns without a callback when the previous value equals the
// result. For a non-zero previous value it stores the second stack argument
// at +0xB48; for a zero previous value it stores zero there. In both changed
// cases it calls vtable slot +0x18.
//
// 0x005B1960 loads the global state object from 0x007912A0, obtains its
// catalog through 0x00447950, and calls 0x0058F550 with group one and the
// command dword. Its second stack argument is unused. The fourth and third
// arguments are passed as the first and second byte comparisons, followed by
// the fifth argument as the third byte comparison. For catalog result 0x2B it
// refreshes state and selects and deletes the technology-tree screen when
// state +0x9B1 is one and +0xB44 is zero. For command 0x1B with a result other
// than 0x2B it performs the same path. Both paths pass a null transition value
// to 0x00560320 and delete the name at 0x0066F310 through 0x00560510. The
// command always returns zero.
//
// Byte-equivalence verification is still pending.

#include "one_button_tech_tree.h"

#include <cstddef>
#include <cstring>

extern "C" aoe2::pc::SharedBaseRegistry SharedBaseRegistry_007861B8;
extern "C" aoe2::pc::TechnologyTreeStateObject *TechnologyTreeStatePointer_007912A0;
extern "C" const char16_t OneButtonTechTreeScreenName_0066F310[];

namespace aoe2::pc {

std::int32_t TechnologyTreeCatalog::FindEntry(
    std::int32_t group,
    std::int32_t match000,
    std::uint8_t match008,
    std::uint8_t match009,
    std::uint8_t match00A) const {
    if (group < 0 || group >= groupCount) {
        return -1;
    }

    const std::int32_t count = groupCounts010[group];
    if (count <= 0) {
        return -1;
    }

    const TechnologyTreeEntry *entry = groups00C[group];
    for (std::int32_t index = 0; index < count; ++index) {
        if (entry->match000 == match000 &&
            entry->match008 == match008 &&
            entry->match009 == match009 &&
            entry->match00A == match00A) {
            return index;
        }
        ++entry;
    }

    return -1;
}

std::int32_t TechnologyTreeQueryObject::IsState4() const {
    return state1E3C == 4 ? 1 : 0;
}

std::uint8_t TechnologyTreeStateObject::GetField9B1() const {
    return field9B1;
}

std::uint8_t TechnologyTreeStateObject::GetField9B2() const {
    return field9B2;
}

std::int32_t TechnologyTreeStateObject::RefreshIfAllowed(
    std::uint8_t force) const {
    if (mode1E0 == 7) {
        return 0;
    }

    if (force == 0 && GetField9B2() == 0) {
        return 0;
    }

    return query1B8->IsState4();
}

void TechnologyTreeStateObject::InvokeCallbackSlot18() {
    using StateCallback = void (TechnologyTreeStateObject::*)();

    void *const *vtable = static_cast<void *const *>(vtablePointer);
    void *vtableEntry = vtable[0x18 / sizeof(void *)];

    alignas(StateCallback) unsigned char callbackStorage[
        sizeof(StateCallback)
    ] = {};
    std::memcpy(callbackStorage, &vtableEntry, sizeof(vtableEntry));

    StateCallback callback;
    std::memcpy(&callback, callbackStorage, sizeof(callback));
    (this->*callback)();
}

void TechnologyTreeStateObject::UpdateFieldB44(
    std::int32_t previousValue,
    std::int32_t value) {
    const std::int32_t refreshedValue = RefreshIfAllowed(1);
    fieldB44 = refreshedValue;

    if (previousValue == refreshedValue) {
        return;
    }

    fieldB48 = previousValue != 0 ? value : 0;
    InvokeCallbackSlot18();
}

std::int32_t OneButtonTechTreeScreen::HandleCommand(
    std::uint32_t argument004,
    std::uint32_t unused008,
    std::uint32_t match00C,
    std::uint32_t match010,
    std::uint32_t match014) {
    static_cast<void>(unused008);

    TechnologyTreeStateObject *state = TechnologyTreeStatePointer_007912A0;
    TechnologyTreeCatalog *catalog = state->catalog12AC;
    const std::int32_t category = catalog->FindEntry(
        1,
        static_cast<std::int32_t>(argument004),
        static_cast<std::uint8_t>(match010),
        static_cast<std::uint8_t>(match00C),
        static_cast<std::uint8_t>(match014));

    bool updateAndSelect = false;
    if (category == 0x2B) {
        updateAndSelect = true;
        if (state->GetField9B1() == 1 && state->fieldB44 == 0) {
            state->UpdateFieldB44(0, 0);
        }
    } else if (argument004 == 0x1B) {
        updateAndSelect = true;
        if (state->GetField9B1() == 1 && state->fieldB44 == 0) {
            state->UpdateFieldB44(0, 0);
        }
    }

    if (updateAndSelect) {
        const char16_t *screenName = screenObject->GetSharedBaseName();
        SharedBaseRegistry_007861B8.SelectObjectByName(screenName, nullptr);
        SharedBaseRegistry_007861B8.DeleteObjectByName(
            OneButtonTechTreeScreenName_0066F310);
    }

    return 0;
}

} // namespace aoe2::pc
