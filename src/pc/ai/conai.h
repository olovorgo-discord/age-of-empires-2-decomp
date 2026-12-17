#ifndef AOE2_PC_AI_CON_AI_H
#define AOE2_PC_AI_CON_AI_H

#include "ai_object_identity.h"

namespace aoe2::pc {

struct ConAIObject {
    void *vtablePointer;
    std::uint32_t field04;
    std::uint32_t field08;
    std::uint32_t field0C;
    char field10[0x50 - 0x10];
    float field50;
    float field54;
    float field58;
    float field5C;
    float field60;
    float field64;
    std::uint32_t field68;
    void *field6C;
    void *field70;
    std::uint32_t field74;
    std::uint32_t field78;
    std::uint32_t field7C;

    ConAIObject *Construct005FD640();
    ConAIObject *DeletingDestroy005FD6A0(std::uint32_t deletingFlags);
    ConAIObject *Construct005FD6C0(std::uint32_t field04, std::uint32_t field08, std::uint32_t field0C, const char *text, float field50,
                                   float field54, float field58, float field5C, float field60, float field64);
    ConAIObject *ConstructCopy005FD730(const ConAIObject *source);
    void ScalarDestroy005FD7B0();

    char *GetText005FD7C0();
    float GetField50_005FD7D0();
    float GetField54_005FD7E0();
    float GetField58_005FD7F0();
    float GetField5C_005FD800();
    float GetField60_005FD810();
    float GetField64_005FD820();
    std::uint32_t GetField68_005FD830();
    void SetField50_005FD840(float value);

    ConAIObject *Construct005FC160();
    ConAIObject *DeletingDestroy005FC190(std::uint32_t deletingFlags);
    ConAIObject *Construct005FC1B0(float field50, float field54, float field58, float field5C, float field60, float field64, std::uint32_t field04,
                                   const char *text);
    ConAIObject *ConstructCopy005FC210(const ConAIObject *source);
    void ScalarDestroy005FC250();

    static bool AreFieldsEqual005FC270(const ConAIObject &left, const ConAIObject &right);
    std::uint32_t GetField7C_005FC2A0();
    void SetField74_005FC2B0(std::uint32_t value);
    void SetField78_005FC2C0(std::uint32_t value);
    void IncrementField7C_005FC2D0();
    void DecrementField7C_005FC2E0();
    void SetField7C_005FC300(std::uint32_t value);
};

static_assert(offsetof(ConAIObject, vtablePointer) == 0x000);
static_assert(offsetof(ConAIObject, field04) == 0x004);
static_assert(offsetof(ConAIObject, field08) == 0x008);
static_assert(offsetof(ConAIObject, field0C) == 0x00C);
static_assert(offsetof(ConAIObject, field10) == 0x010);
static_assert(sizeof(ConAIObject::field10) == 0x040);
static_assert(offsetof(ConAIObject, field50) == 0x050);
static_assert(offsetof(ConAIObject, field54) == 0x054);
static_assert(offsetof(ConAIObject, field58) == 0x058);
static_assert(offsetof(ConAIObject, field5C) == 0x05C);
static_assert(offsetof(ConAIObject, field60) == 0x060);
static_assert(offsetof(ConAIObject, field64) == 0x064);
static_assert(offsetof(ConAIObject, field68) == 0x068);
static_assert(offsetof(ConAIObject, field6C) == 0x06C);
static_assert(offsetof(ConAIObject, field70) == 0x070);
static_assert(offsetof(ConAIObject, field74) == 0x074);
static_assert(offsetof(ConAIObject, field78) == 0x078);
static_assert(offsetof(ConAIObject, field7C) == 0x07C);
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
    std::int32_t field308;
    std::int32_t field30C;
    std::uint32_t field310;

    ConAIComponent *Construct005FADA0(std::uint32_t ownerId, std::uint32_t argument008);
    ConAIComponent *Construct005FAEC0(std::uint32_t ownerId, std::uint32_t streamDescriptor);
    ConAIComponent *DeletingDestroy005FAEA0(std::uint32_t deletingFlags);
    void ScalarDestroy005FB3D0();
    std::uint32_t Serialize005FB450(std::uint32_t serializer);
    std::uint32_t LoadPlan005FB930(const char *planName, std::int32_t field308, std::int32_t field30C, float field2FC, float field300,
                                   float field304);
    char *GetText005FBC10();
    void UpdateFirstList005FBC20(std::int32_t field308, std::int32_t field30C, float field2FC, float field300, float field304);
    void MatchQuerySetField78_005FBE10(const ConAIObject *query, std::uint32_t value);
    std::uint32_t MatchQueryGetField0C_005FBE60(const ConAIObject *query, std::uint32_t flag);
    std::uint32_t MatchPositionGetField0C_005FBEE0(float x, float y, std::uint32_t flag);
    void MatchPositionIncrementField7C_005FBF70(float x, float y, std::int32_t count);
    void MatchPositionDecrementField7C_005FBFA0(float x, float y, std::int32_t count);
    ConAIObject *FindPositionFirstOrSecondList_005FBFD0(float x, float y);
    ConAIObject *FindPositionSecondList_005FC070(float x, float y);
    void DestroyFirstList005FC0C0();
    void DestroySecondList005FC110();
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
void TransferSerializationData_00542AA0(std::uint32_t serializer, const void *source, std::uint32_t size);
std::uint32_t CallConAIObjectGetter00553EA0(aoe2::pc::ConAIObject *object);
std::uint32_t CallConAIObjectGetter00439380(aoe2::pc::ConAIObject *object);
std::uint32_t CallConAIObjectGetter005812D0(aoe2::pc::ConAIObject *object);
std::uint32_t CallConAIObjectGetter005FD4D0(aoe2::pc::ConAIObject *object);
std::uint32_t CallConAIObjectGetter005629D0(aoe2::pc::ConAIObject *object);
void CallConAIObjectSetter005FD840(aoe2::pc::ConAIObject *object, float value);
void CallConAIObjectSetter005FD850(aoe2::pc::ConAIObject *object, float value);
void CallConAIObjectSetter005FD860(aoe2::pc::ConAIObject *object, float value);
void CallConAIObjectMethod_004392D0(aoe2::pc::ConAIObject *object, std::uint32_t value);
void CallConAIObjectMethod_005CA680(aoe2::pc::ConAIObject *object, std::uint32_t value);
void CallConAIObjectMethod_005FD870(aoe2::pc::ConAIObject *object, std::uint32_t value);
void CallConAIHistoryLog_005F63A0(aoe2::pc::AIObjectIdentity *identity, const char *format, ...);
int FormatText_0061442B(char *destination, const char *format, ...);
char *ReadTextLine_006156B0(char *destination, std::uint32_t count, PCAIHistoryStream *stream);
int ScanText_0061567C(const char *text, const char *format, ...);
char *FindTextInString_00614E60(char *text, const char *needle);
int CallTextPathMethod_006146B8(const char *text);
void *AllocateMemory_006137B0(std::uint32_t size);
void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count);

} // extern "C"

#endif
