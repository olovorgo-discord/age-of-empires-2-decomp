#ifndef SUB_LIST_H
#define SUB_LIST_H

#include "base_list.h"

#include <cstdint>

#define V_SLOT_10(base) \
    virtual void* v##base##0(); virtual void* v##base##1(); virtual void* v##base##2(); virtual void* v##base##3(); virtual void* v##base##4(); \
    virtual void* v##base##5(); virtual void* v##base##6(); virtual void* v##base##7(); virtual void* v##base##8(); virtual void* v##base##9();

struct Vec3 {
    float x;
    float y;
    float z;
};

struct SubListHelper {
    virtual void* v0();
    virtual void* Method3(void *self, void *field4, void *other, float x, float y, float z, int mode, int b);
};

struct NodeItem {
    unsigned char m_field0;
    char pad_1[0xD];
    short m_fieldE;
    char pad_10[0xA0 - 0x10];
    void *m_fieldA0;
    float m_fieldA4;
    char pad_A8[0xC8 - 0xA8];
    SubListHelper *m_fieldC8;
    short m_fieldCC_short;
    unsigned char m_fieldCE;
    char pad_CF;
    float m_fieldD0;
};

struct ScaleInfo {
    char pad_00[0x70];
    float m_scale;
};

struct PCSubListStreamContext {
    void *vtablePointerAt00;
    std::uint32_t field04;
    void *worldAt08;
    void *entitySourceAt0C;
    unsigned char padding10[0x24 - 0x10];
    void *field24;
    unsigned char padding28[0x38 - 0x28];
    union {
        std::uint32_t field38Bits;
        float field38Float;
    };
    union {
        std::uint32_t field3CBits;
        float field3CFloat;
    };
};

struct PCSubListLookupOwner {
    unsigned char padding00[0x74];
    void *lookupContextAt74;
};

struct PCSubListWorld {
    unsigned char field00[0x18];
    void *field18;
    unsigned char padding1C[0xFC - 0x1C];
    void *entityGroupsAtFC;
};

struct PCSubListMasterObjects {
    void *vtableAt00;
    struct PCSubListMasterRecord **recordsAt04;
    std::int16_t countAt08;
};

struct PCSubListMasterRecord {
    unsigned char padding00[0x06];
    std::uint16_t identifierAt06;
    unsigned char padding08[0x34 - 0x08];
    std::int32_t candidateAt34;
    std::int32_t candidateAt38;
    std::int32_t candidateAt3C;
    std::int32_t candidateAt40;
};

struct PCSubListMasterWorld {
    unsigned char padding00[0xFC];
    PCSubListMasterObjects *masterObjectsAtFC;
};

struct PCSubListPlayer {
    unsigned char padding00[0x10];
    std::int32_t targetTypeAt10;
};

struct PCSubListEntityGroup {
    void *field00;
    void **entitiesAt04;
};
struct PCSubListResolverSource {
    void *vtablePointerAt00;
    unsigned char padding04[0x8C - 0x04];
    void *lookupContextAt8C;
};

struct PCSubListTerrainSource {
    unsigned char padding00[0x34];
    void *terrainAt34;
};

struct PCSubListCounter {
    unsigned char padding00[0x04];
    std::int32_t countAt04;
};

struct PCSubListTarget {
    unsigned char identifierPadding04[4];
    std::uint32_t identifier;
    unsigned char padding08[0x48 - 0x08];
    unsigned char stateAt48;
};
struct WorldContainer {
    char pad_00[0x6C];
    int m_count;
    NodeItem **m_items;
    char pad_74[0xB94 - 0x74];
    void *m_fieldB94;
    void *m_fieldB98;
    char pad_B9C[0xBAC - 0xB9C];
    ScaleInfo *m_fieldBAC;
};

struct SpatialObj1 {
    virtual void* v0(); virtual void* v1(); virtual void* v2();
    virtual void* v3(); virtual void* v4(); virtual void* v5();
    virtual void* v6(); virtual void* v7();
    virtual int v8();
    virtual void* v9(); virtual void* v10(); virtual void* v11();
    virtual void* v12(); virtual void* v13(); virtual void* v14();
    virtual void* v15(); virtual void* v16(); virtual void* v17();
    virtual void* v18(); virtual void* v19(); virtual void* v20();
    virtual void* v21();
    short m_field4;
    short type;
    char pad_08[4];
    unsigned char m_fieldC;
    char pad_0D[0x24 - 0xD];
    float f24;
};

struct OtherObj {
    char pad_00[4];
    NodeItem *m_field4;
    char pad_08[0x24 - 8];
    short m_field24_short;
};

struct TargetEntity {
    V_SLOT_10(0)
    V_SLOT_10(1)
    V_SLOT_10(2)
    V_SLOT_10(3)
    V_SLOT_10(4)
    virtual void Method50(void *player, short id, int zero);
    virtual void Method51(void *player);

    char pad_04[0x20];
    short m_id;
};

class SubList {
public:
    virtual void* v0(); virtual void* v1(); virtual void* v2(); virtual void* v3(void *player = 0); virtual void* v4();
    virtual void* v5(); virtual void* v6(); virtual void* v7(); virtual void* v8(); virtual void* v9();
    virtual void* v10(); virtual void* v11(); virtual void* v12(); virtual void* v13(); virtual void* v14();
    virtual void* v15(); virtual void* v16();
    virtual void* v17(void *a = 0, void *b = 0, void *c = 0);
    virtual void* v18(); virtual void* v19();
    virtual void* v20(); virtual void* v21(int a1); virtual void* v22(void *item); virtual void* v23();
    virtual void* v24(void *item = 0);
    virtual void* v25(); virtual void* v26(void *item); virtual void* v27(); virtual void* v28(); virtual void* v29();
    V_SLOT_10(3)
    virtual void* v40(); virtual void* v41();
    virtual void* v42(void *other, float x, float y, float z);
    virtual void* v43(); virtual void* v44(); virtual void* v45(); virtual void* v46(); virtual void* v47(); virtual void* v48(); virtual void* v49();
    V_SLOT_10(5)
    V_SLOT_10(6)
    virtual void* v70();
    virtual float GetRange();
    virtual void* v72(); virtual void* v73();
    virtual void* v74(); virtual void* v75(); virtual void* v76(); virtual void* v77(); virtual void* v78(); virtual void* v79();
    V_SLOT_10(8)
    V_SLOT_10(9)
    V_SLOT_10(10)
    V_SLOT_10(11)
    V_SLOT_10(12)
    virtual void* v130(); virtual void* v131(); virtual void* v132(); virtual void* v133(); virtual void* v134();
    virtual void* v135(); virtual Vec3 v136(); virtual void* v137(); virtual void* v138(); virtual void* v139();
    V_SLOT_10(14)
    V_SLOT_10(15)
    V_SLOT_10(16)
    V_SLOT_10(17)
    V_SLOT_10(18)
    virtual void* v190(void *other = 0, int a = 0, int b = -1); virtual void* v193(short arg); virtual void* v194(void *p);
    virtual void* v195(); virtual void* v196(void *p);
    virtual void* v197();
    virtual void* v198();
    virtual void* v199(short action_id, void *other, float x, float y, float z);
    virtual void* v200();
    virtual BaseList* v201();

    union {
        short m_field4_short;
        struct NodeItem *m_field4;
    };
    struct WorldContainer *m_field8;
    unsigned char m_fieldC;
    char pad_D[3];
    int m_field10;
    int m_field14;
    int m_field18;
    int m_field1C;
    union { int m_field20; float m_field20_float; };
    union { int m_field24; float m_field24_float; };
    union { int m_field28; float m_field28_float; };
    int m_field2C;
    void *m_field30;
    ListItem *m_field34;
    union {
        void *m_field38;
        struct {
            char pad_38;
            unsigned char m_field39;
        };
    };
    unsigned char m_field3C;
    unsigned char m_field3D;
    char pad_3E[0x44 - 0x3E];
    float m_field44;
    float m_field48;
    char pad_4C[0x64 - 0x4C];
    int m_field64;
    float m_field68;
    char pad_6C[0x7C - 0x6C];
    float m_field7C;
    char pad_80[0x8C - 0x80];
    short m_field8C_short;
    char pad_8E[0x90 - 0x8E];
    Vec3 m_field90;
    Vec3 m_field9C;
    char pad_A8[0xB4 - 0xA8];
    int m_fieldB4;
    char pad_B8[0xC0 - 0xB8];
    int m_fieldC0;
    char pad_C4[0xC5 - 0xC4];
    unsigned char m_fieldC5;
    char pad_C6[2];
    void *m_fieldC8;
    BaseList *m_fieldCC;

    int SetupSpatial();
    int Setup(void *stream);
    void* CreateSubList();
    void Action();
    void Save(void *stream);
    void Free();
    void Teardown();
    void Noop();
    void Notify(void *other);
    NodeItem* func_0013A700(void *other, float x, float y, float z);
    void func_0013A870(short index);
    void func_0013A910(short id);
    void func_0013A9B0(void *item);
    void func_0013A9D0(void *item);
    void func_0013AA20(void *item);
    void func_0013AA40();
    int func_0013AA80();
    void func_0013AB90(int arg1);
    void func_0013ABF0(int msg);
    int func_0013AC40();
    int func_0013AC70();
    int func_0013ACA0();
    void* func_0013ADC0();
    void* func_0013AE00(void *other, int mode, float x, float y, float z);
    int func_0013AF70();
    float func_0013AFC0();
    int func_0013AFD0();
    int func_0013B020();
    int func_0013B070(int id);
    void func_0013B0B0(short action_id, SubList *other, float x, float y, float z);
    Vec3 func_0013B360();
    float func_0013B380();
    short func_0013B390();
    int func_0013B3A0();
    int func_0013B3B0();
    Vec3 func_0013B3C0();
    float func_0013B3E0();
    int func_0013B3F0();
    int func_0013B400();
    int func_0013B410();
    void func_0013B420(WorldContainer *world);
    int func_0013B470();
    float func_0013B480();
    float func_0013B490();
    float func_0013B4A0();
    float func_0013B4B0();
    float func_0013B4C0();
    int func_0013B4D0();
    float func_0013B4E0();
    float func_0013B4F0();
    float func_0013B500();
    int func_0013B510();
    int func_0013B520();
    int func_0013B530();
    void func_0013B540();
    int func_0013B550();
    int func_0013B560();
    int func_0013B570();
    int func_0013B580();
    int func_0013B590();
    int func_0013B5A0();
    int func_0013B5B0();
    int func_0013B5C0();
    int func_0013B5D0();
    int func_0013B5E0();
    int func_0013B5F0();
    int func_0013B600();
    int func_0013B610();
    int func_0013B620();
    int func_0013B630();
    int func_0013B640();
    int func_0013B650();
    int func_0013B660();
    int func_0013B670();
    int func_0013B680();
    int func_0013B690();
    int func_0013B6A0();
    float func_0013B6B0();
    int func_0013B6C0();
    int func_0013B6D0();
    void func_0013B6E0();
    int func_0013B6F0();
    int func_0013B700();
    void func_0013B710(void *param1, void *param2, int do_setup);
    void func_0013B740(void *param1, int do_setup);
    void func_0013B820();
    SubList *Construct005FD970(void *argument04, void *argument08, std::uint32_t argument00C);
    SubList *Construct005FD9D0(void *argument04, std::uint32_t argument008);
    SubList *DeletingDestroy005FD9B0(std::uint32_t deletingFlags);
    int StreamSetup005FDA30(void *argument04, void *argument08);
    int PlayerSetup005FDB90(void *argument04);
    void Teardown005FDA00();
    void *CreateSubList_005FDBE0(void *argument04);
    void ResolveReferencesAndRefreshItems_005FDC50();
    void Serialize_005FDCA0(void *serializer);
    short GetField4LowWord_005FDDD0();
    bool ReturnFalseTwoArguments_005FDDF0(void *argument04, void *argument08);
    bool InvalidateTargets_005FDE00();
    bool InvalidateTargetsAndEvaluateCollection_005FDE40();
    void SetField10_005FDE90(void *target);
    void SetField14_005FDF10(void *target);
    void UpdateMaster_005FDF90(void *world);
    void GetActionName_005FE070(void *destination);
    float GetField20Float_005FE190();
    float GetField24Float_005FE1A0();
    float GetField28Float_005FE1B0();
    void SetField3C_005FE1C0(std::uint8_t value);
    void SelectMoveOrWait_005FE280(std::uint8_t argument);
    void SetAction_005FE2D0(std::uint8_t action);
    std::uint8_t ValidateAndExecute_005FE480();
    void *ResolveField18Target_005FE1D0();
    void *ResolveField1CTarget_005FE1F0();
    SubList *ConstructDerivedSubList_005FE210(void *argument04, void *argument08);
    SubList *ConstructDerivedParameterSubList_005FE240(void *argument04, std::uint32_t argument008, std::uint32_t argument00C,
                                                        std::uint32_t argument010, std::uint32_t argument014);
};

extern "C" {
    void *CallSubListCreateSubList_005FDBE0(SubList *self, void *argument);
    void CallSubListField10Method_005FDE90(SubList *self, void *argument04);
    void CallSubListField14Method_005FDF10(SubList *self, void *argument04);
    void CallSubListItemDeletingDestroy(void *item, std::uint32_t deletingFlags);
    void FreeMemory_006137BE(void *pointer);
    void ReadGuardedBytes_00542850(void *serializationContext, void *destination, std::uint32_t count);
    void LoadSubListItems_00601510(ListItem *list, void *serializationContext);
    void *ResolveEntityByIndex_004D13A0(void *serializationContext, std::uint16_t index);
    void *AllocateMemory_006137B0(std::uint32_t size);
    void ConstructSubListCollection_006014B0(void *collection, void *context);
    void IterateSubListCollection_00601580(ListItem *list);
    void SerializeSubListCollection_006015A0(ListItem *list, std::uint32_t serializer);
    void *ResolveReferencedObject_004D1380(void *context, void *reference);
    void TransferSerializationData_00542AA0(std::uint32_t serializer, const void *source, std::uint32_t size);
    void CallSubListSetField10Method_005FDE90(SubList *self, void *target);
    void CallSubListSetField14Method_005FDF10(SubList *self, void *target);
    bool CallSubListFirstCollectionItemMethod_005FDE40(void *item);
    void *ResolveTargetById_00411460(void *lookupContext, std::int32_t identifier);
    void InvokeTargetDetachMethodD0(void *target, void *context);
    void InvokeTargetAttachMethodCC(void *target, void *context, std::uint16_t word04, std::uint32_t flags);
    void CallSubListEventMethod44_005FDF90(SubList *self, void *world, void *currentMaster, void *masterRecord);
    void CallSubListCollectionEventMethod1C_005FDF90(void *list, void *world, void *currentMaster, void *masterRecord);
    void CallPlayerNotificationMethod4C_005FDF90(void *player, std::int32_t notification);
    void CallSubListSetAction_005FE2D0(SubList *self, std::int32_t action);
    void CallSubListCollectionClear_006015E0(ListItem *list);
    void CallSubListContextObjectSlot40(PCSubListStreamContext *object, void *argument);
    std::uint8_t CallSubListCollectionEvaluate_00601BD0(ListItem *list);
    void CallSubListContextObjectSlot170(PCSubListStreamContext *object, std::uint32_t field04First, std::uint32_t field04Second,
                                          std::uint32_t eventCode, std::uint32_t category, std::uint32_t argument5,
                                          std::uint32_t argument6);
    std::int32_t CallSubListResolvePoint_005FE910(SubList *self);
    std::uint32_t CallSubListPrimaryPositionQuery_004D3740(PCSubListStreamContext *object, std::int32_t point,
                                                           std::uint32_t mask);
    std::uint32_t CallSubListVirtualSlot60(SubList *self);
    bool CallSubListSecondaryPositionTest_004D3070(PCSubListStreamContext *object, std::int32_t point);
    std::int32_t CallSubListFloatToInt_006139E4(float value);
    std::uint8_t CallSubListTerrainType_00584E00(void *terrain, std::int32_t x, std::int32_t y);
    void CallSubListResolverSlot124(PCSubListResolverSource *object, std::uint32_t field04First, std::uint32_t field04Second,
                                    std::uint32_t eventCode, std::uint32_t category, std::uint32_t argument5,
                                    std::uint32_t argument6);
    void *CallSubListCoordinateLookup_0057EE00(void *lookupContext, void *source);
    bool CallSubListCoordinateTransform_0057B7E0(void *lookup, std::uint32_t field38, std::uint32_t field3C, std::uint32_t x,
                                                 std::uint32_t y, float *xOut, float *yOut);
    void *CallSubListActionConstructor_005FFCA0(void *memory, void *context, std::uint32_t field20, std::uint32_t field24,
                                                std::uint32_t field28, float field40, void *field38);
    void CallSubListCollectionAdd_00601C20(ListItem *list, void *item);
    void CallSubListConstruct005FD970(SubList *self, void *argument04, void *argument08, std::uint32_t argument00C);
    void CallSubListConstruct005FD9D0(SubList *self, void *argument04, std::uint32_t argument008);
    int func_0013B8A0(SubList *self, void *stream, void *player);
    int func_0013BA60(SubList *self, void *player);
    void* func_0013BAD0(SubList *self);
    void func_0013BAE0(SubList *self);
    void func_0013BB70(SubList *self, void *stream);
    short func_0013BD10(SubList *self);
    void func_0013BD20(SubList *self);
    int func_0013BD30(SubList *self);
    int func_0013BD40(SubList *self);
    int func_0013BD50(SubList *self);
    int func_0013BD60(SubList *self);
    int func_0013BD70(SubList *self);
    void func_0013BD80(SubList *self, char val);
    int func_0013BD90(SubList *self);
    int func_0013BE10(SubList *self);
    int func_0013BE90(SubList *self);
    void func_0013BF50(SubList *self, void *new_target);
    void func_0013C010(SubList *self, void *new_target);
    void func_0013C0D0(SubList *self, void *param1);
    void func_0013C250(SubList *self);
}

struct PlayerContext {
    V_SLOT_10(0)
    virtual void* v10(); virtual void* v11(); virtual void* v12(); virtual void* v13(); virtual void* v14();
    virtual void* v15(); virtual void* v16();
    virtual void* Method17(int val);

    char pad_04[12];
    int m_target_type;
};

#undef V_SLOT_10

#endif // SUB_LIST_H
