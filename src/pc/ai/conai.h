#ifndef AOE2_PC_AI_CON_AI_H
#define AOE2_PC_AI_CON_AI_H

#include "ai_object_identity.h"

namespace aoe2::pc {

struct ConAIObject {
    void *vtablePointer;
    unsigned char reserved004[0x6C - 0x004];
    void *field6C;
    void *field70;
    void *field74;
    void *field78;
    void *field7C;
};

static_assert(offsetof(ConAIObject, field6C) == 0x6C);
static_assert(offsetof(ConAIObject, field70) == 0x70);
static_assert(offsetof(ConAIObject, field74) == 0x74);
static_assert(offsetof(ConAIObject, field78) == 0x78);
static_assert(offsetof(ConAIObject, field7C) == 0x7C);
static_assert(sizeof(ConAIObject) == 0x80);

struct ConAIComponent : AIObjectIdentity {
    std::int32_t fieldF0;
    ConAIObject fieldF4;
    std::int32_t field174;
    ConAIObject field178;
    char field1F8[0x2FC - 0x1F8];
    float field2FC;
    float field300;
    float field304;
    std::uint32_t field308;
    std::uint32_t field30C;
    std::uint32_t field310;

    ConAIComponent *Construct005FADA0(std::uint32_t ownerId, std::uint32_t argument008);
    ConAIComponent *Construct005FAEC0(std::uint32_t ownerId, std::uint32_t streamDescriptor);
    ConAIComponent *DeletingDestroy005FAEA0(std::uint32_t deletingFlags);
    void ScalarDestroy005FB3D0();
};

static_assert(offsetof(ConAIComponent, fieldF0) == 0x0F0);
static_assert(offsetof(ConAIComponent, fieldF4) == 0x0F4);
static_assert(offsetof(ConAIComponent, field174) == 0x174);
static_assert(offsetof(ConAIComponent, field178) == 0x178);
static_assert(offsetof(ConAIComponent, field1F8) == 0x1F8);
static_assert(sizeof(ConAIComponent::field1F8) == 0x104);
static_assert(offsetof(ConAIComponent, field2FC) == 0x2FC);
static_assert(offsetof(ConAIComponent, field300) == 0x300);
static_assert(offsetof(ConAIComponent, field304) == 0x304);
static_assert(offsetof(ConAIComponent, field308) == 0x308);
static_assert(offsetof(ConAIComponent, field30C) == 0x30C);
static_assert(offsetof(ConAIComponent, field310) == 0x310);
static_assert(sizeof(ConAIComponent) == 0x314);

} // namespace aoe2::pc

extern "C" {

void ConstructConAIObject_005FC160(aoe2::pc::ConAIObject *object);
void DestroyFirstConAIList_005FC0C0(aoe2::pc::ConAIComponent *object);
void DestroySecondConAIList_005FC110(aoe2::pc::ConAIComponent *object);
aoe2::pc::ConAIObject *ConstructSerializedConAIObject_005FC1B0(aoe2::pc::ConAIObject *object, std::uint32_t value1, std::uint32_t value2,
                                                               std::uint32_t value3, std::uint32_t value4, std::uint32_t value5, std::uint32_t value6,
                                                               std::uint32_t value7, const char *text);
void SetConAIObjectField74_005FC2B0(aoe2::pc::ConAIObject *object, std::uint32_t value);
void SetConAIObjectField78_005FC2C0(aoe2::pc::ConAIObject *object, std::uint32_t value);
void SetConAIObjectField7C_005FC300(aoe2::pc::ConAIObject *object, std::uint32_t value);
void CallConAIObjectMethod_004392D0(aoe2::pc::ConAIObject *object, std::uint32_t value);
void CallConAIObjectMethod_005CA680(aoe2::pc::ConAIObject *object, std::uint32_t value);
void CallConAIObjectMethod_005FD870(aoe2::pc::ConAIObject *object, std::uint32_t value);
void *AllocateMemory_006137B0(std::uint32_t size);
void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count);

} // extern "C"

#endif
