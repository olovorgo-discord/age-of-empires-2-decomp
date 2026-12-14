// Behavior test for PC callables 0x0043E320, 0x0043E370, 0x0043E3C0,
// and the shared-base object lookup at 0x005601E0.

#include "game_world.h"

#include <cstdint>
#include <iostream>

namespace {

constexpr int kMismatch = 2;

void Check(bool condition, const char *what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << '\n';
        throw kMismatch;
    }
}

void VerifyLayoutContracts() {
    static_assert(offsetof(aoe2::pc::GameWorld, mode1e0) == 0x1e0);
    static_assert(offsetof(aoe2::pc::GameWorld, reference1820) == 0x1820);
    static_assert(offsetof(aoe2::pc::GameWorld, subStructure1b34) == 0x1b34);
    static_assert(sizeof(aoe2::pc::GameWorld) >= 0x1b34);
    static_assert(offsetof(aoe2::pc::GameWorldReferenceObject, field1070) == 0x1070);
    static_assert(offsetof(aoe2::pc::GameWorldReferenceObject, field1074) == 0x1074);
    static_assert(offsetof(aoe2::pc::GameWorldNamedScreenObject, sharedBase) == 0x0000);
    static_assert(offsetof(aoe2::pc::GameWorldNamedScreenObject, field90c) == 0x90c);
    static_assert(offsetof(aoe2::pc::GameWorldNamedScreenObject, field910) == 0x910);
}

void LinkRegistry(
    aoe2::pc::SharedBaseRegistry &registry,
    aoe2::pc::SharedBaseRegistryNode &sentinel,
    aoe2::pc::SharedBaseRegistryNode &node,
    aoe2::pc::SharedBaseObject *object) {
    registry = {};
    sentinel = {};

    if (object == nullptr) {
        sentinel.previous = &sentinel;
        sentinel.next = &sentinel;
        registry.sentinel014 = &sentinel;
        registry.nodeCount018 = 0;
        return;
    }

    node = {};
    node.object = object;
    node.previous = &sentinel;
    node.next = &sentinel;
    sentinel.previous = &node;
    sentinel.next = &node;
    registry.sentinel014 = &sentinel;
    registry.nodeCount018 = 1;
}

} // namespace

extern "C" aoe2::pc::SharedBaseRegistry SharedBaseRegistry_007861B8 = {};
extern "C" const char16_t ScenarioEditorScreen_0066F050[] =
    u"Scenario Editor Screen";

int main() {
    VerifyLayoutContracts();

    aoe2::pc::SharedBaseRegistry registry;
    aoe2::pc::SharedBaseRegistryNode registrySentinel;
    aoe2::pc::SharedBaseRegistryNode matchingNode;
    aoe2::pc::GameWorldNamedScreenObject namedScreenObject{};

    namedScreenObject.sharedBase.sharedBaseName = ScenarioEditorScreen_0066F050;
    LinkRegistry(
        registry, registrySentinel, matchingNode, &namedScreenObject.sharedBase);

    Check(registry.FindObjectByName(ScenarioEditorScreen_0066F050) ==
              &namedScreenObject.sharedBase,
          "0x005601E0 returns the matching shared-base object");
    Check(registry.FindObjectByName(u"No Such Screen") == nullptr,
          "0x005601E0 returns null for a missing shared-base name");

    aoe2::pc::GameWorld world{};
    aoe2::pc::GameWorldReferenceObject referenceObject{};
    int referenceField1070Storage = 0x1000;
    int referenceField1074Storage = 0x1004;
    int namedField90cStorage = 0x2000;
    int namedField910Storage = 0x2004;

    referenceObject.field1070 = &referenceField1070Storage;
    referenceObject.field1074 = &referenceField1074Storage;
    namedScreenObject.field90c = &namedField90cStorage;
    namedScreenObject.field910 = &namedField910Storage;
    world.reference1820 = &referenceObject;

    for (std::uint32_t mode = 0; mode <= 9; ++mode) {
        world.mode1e0 = mode;
        if (mode == 4 || mode == 5 || mode == 6) {
            Check(world.Accessor0043E320() == &referenceField1070Storage,
                  "0x0043E320 reads +0x1070 in modes 4, 5, and 6");
            Check(world.Accessor0043E370() == &referenceField1074Storage,
                  "0x0043E370 reads +0x1074 in modes 4, 5, and 6");
        } else if (mode == 7) {
            SharedBaseRegistry_007861B8 = registry;
            Check(world.Accessor0043E320() == &namedField90cStorage,
                  "0x0043E320 resolves the named screen and reads +0x90C");
            Check(world.Accessor0043E370() == &namedField910Storage,
                  "0x0043E370 resolves the named screen and reads +0x910");
        } else {
            Check(world.Accessor0043E320() == nullptr,
                  "0x0043E320 returns null outside modes 4 through 7");
            Check(world.Accessor0043E370() == nullptr,
                  "0x0043E370 returns null outside modes 4 through 7");
        }
    }

    for (std::uint32_t mode :
         {std::uint32_t{4}, std::uint32_t{5}, std::uint32_t{6}}) {
        world.mode1e0 = mode;
        world.reference1820 = nullptr;
        Check(world.Accessor0043E320() == nullptr,
              "0x0043E320 checks the +0x1820 reference for null");
        Check(world.Accessor0043E370() == nullptr,
              "0x0043E370 checks the +0x1820 reference for null");
        world.reference1820 = &referenceObject;
    }

    world.mode1e0 = 7;
    aoe2::pc::SharedBaseRegistryNode emptySentinel;
    aoe2::pc::SharedBaseRegistryNode emptyNode;
    LinkRegistry(SharedBaseRegistry_007861B8, emptySentinel, emptyNode, nullptr);
    Check(world.Accessor0043E320() == nullptr,
          "0x0043E320 returns null when the named screen is not registered");
    Check(world.Accessor0043E370() == nullptr,
          "0x0043E370 returns null when the named screen is not registered");

    world.mode1e0 = 0;
    SharedBaseRegistry_007861B8 = registry;
    Check(world.SubObject0043E3C0() == world.subStructure1b34,
          "0x0043E3C0 returns the inline object at +0x1B34");

    return 0;
}
