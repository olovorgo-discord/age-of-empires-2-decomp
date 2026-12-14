// Readable 1.0c image target ranges:
//   0x0043E320 through 0x0043E367
//   0x0043E370 through 0x0043E3B7
//   0x0043E3C0 through 0x0043E3C6
//
// 0x0043E320 and 0x0043E370 are 32-bit thiscall accessors. Modes 4, 5, and 6
// read the object at +0x1820 and return the paired fields at +0x1070 and
// +0x1074. Mode 7 resolves the "Scenario Editor Screen" shared-base object
// at 0x0066F050 through the registry at 0x007861B8 and returns the paired
// fields at +0x90C and +0x910. All other modes return null. A null
// indirect reference also returns null. 0x0043E3C0 returns the inline storage at +0x1B34.
//
// Higher-level names for these fields remain unknown.
// Byte-equivalence verification is still pending.

#include "game_world.h"

extern "C" aoe2::pc::SharedBaseRegistry SharedBaseRegistry_007861B8;
extern "C" const char16_t ScenarioEditorScreen_0066F050[];

namespace aoe2::pc {

namespace {

bool UsesIndirectReference(std::uint32_t mode) {
    return mode == 4 || mode == 6 || mode == 5;
}

} // namespace

void *GameWorld::Accessor0043E320() {
    if (UsesIndirectReference(mode1e0)) {
        if (reference1820 != nullptr) {
            return reference1820->field1070;
        }
        return nullptr;
    }

    if (mode1e0 == 7) {
        SharedBaseObject *sharedObject =
            SharedBaseRegistry_007861B8.FindObjectByName(ScenarioEditorScreen_0066F050);
        if (sharedObject != nullptr) {
            return reinterpret_cast<GameWorldNamedScreenObject *>(sharedObject)
                ->field90c;
        }
        return nullptr;
    }

    return nullptr;
}

void *GameWorld::Accessor0043E370() {
    if (UsesIndirectReference(mode1e0)) {
        if (reference1820 != nullptr) {
            return reference1820->field1074;
        }
        return nullptr;
    }

    if (mode1e0 == 7) {
        SharedBaseObject *sharedObject =
            SharedBaseRegistry_007861B8.FindObjectByName(ScenarioEditorScreen_0066F050);
        if (sharedObject != nullptr) {
            return reinterpret_cast<GameWorldNamedScreenObject *>(sharedObject)
                ->field910;
        }
        return nullptr;
    }

    return nullptr;
}

std::uint8_t *GameWorld::SubObject0043E3C0() {
    return subStructure1b34;
}

} // namespace aoe2::pc
