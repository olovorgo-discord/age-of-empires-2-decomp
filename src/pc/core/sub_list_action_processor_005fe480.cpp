// Readable 1.0c image target range:
//   0x005FE480 through 0x005FE65F
//
// 0x005FE480 occupies derived SubList vtable slot +0x28. The PlayStation 2
// corpus identifies the corresponding method as func_0013BE90, the validation
// and nested-node execution method. The PC image expands this virtual method
// into an action-coded state transition.
//
// Action 1 is Done and returns one. Action 4 is Goto. It evaluates collection
// +0x34 through 0x00601BD0; a result from one through five changes Goto to
// Wait through slot +0x5C. Action 6 is Work and performs the two position
// queries, optional virtual slot +0x60 gate, terrain checks, resolver
// notifications, and Wait transition. Action 13 is Failed, notifies context
// slot +0x170 with code 0x1F9, changes to Wait, and returns three. All other
// action values, including Move at action 11, return zero without native
// calls. Byte-equivalence verification is still pending.

#include "sub_list.h"

namespace {

constexpr std::uint8_t kDone = 1;
constexpr std::uint8_t kWait = 2;
constexpr std::uint8_t kGoto = 4;
constexpr std::uint8_t kWork = 6;
constexpr std::uint8_t kFailed = 13;
constexpr std::uint8_t kMinimumHandledCollectionResult = 1;
constexpr std::uint8_t kMaximumHandledCollectionResult = 5;
constexpr std::uint32_t kPrimaryQueryMask = 0x40000000;
constexpr std::uint32_t kContextEvent1F9 = 0x1F9;
constexpr std::uint32_t kResolverEvent206 = 0x206;
constexpr std::uint32_t kResolverEvent207 = 0x207;
constexpr std::uint32_t kEventCategory = 0x266;
constexpr std::int32_t kMissingPoint = -1;
constexpr std::uint32_t kNegativeOneFloatBits = 0xBF800000;
constexpr std::uint8_t kFirstTerminalTerrainResult = 1;
constexpr std::uint8_t kSecondTerminalTerrainResult = 0x16;
constexpr std::uint8_t kThirdTerminalTerrainResult = 0x17;
constexpr std::uint32_t kNotificationArgumentFive = 0;
constexpr std::uint32_t kNotificationArgumentSix = 0;

} // namespace

std::uint8_t SubList::ValidateAndExecute_005FE480() {
    switch (m_fieldC) {
        case kDone:
            return 1;

        case kGoto: {
            const std::uint8_t collectionResult = CallSubListCollectionEvaluate_00601BD0(m_field34);
            if (collectionResult >= kMinimumHandledCollectionResult && collectionResult <= kMaximumHandledCollectionResult) {
                CallSubListSetAction_005FE2D0(this, kWait);
            }
            return 0;
        }

        case kWork: {
            auto *context = reinterpret_cast<PCSubListStreamContext *>(m_field8);

            const std::int32_t primaryPoint = CallSubListResolvePoint_005FE910(this);
            if (primaryPoint != kMissingPoint) {
                const std::uint32_t primaryResult = CallSubListPrimaryPositionQuery_004D3740(context, primaryPoint, kPrimaryQueryMask);
                if (primaryResult == 0) {
                    CallSubListResolverSlot124(static_cast<PCSubListResolverSource *>(context->entitySourceAt0C), context->field04, context->field04,
                                               kResolverEvent207, kEventCategory, kNotificationArgumentFive, kNotificationArgumentSix);
                    CallSubListSetAction_005FE2D0(this, kWait);
                    return 0;
                }
            }

            const bool firstCounterValid = context->field24 != nullptr && static_cast<PCSubListCounter *>(context->field24)->countAt04 > 0;
            if (!firstCounterValid) {
                CallSubListSetAction_005FE2D0(this, kWait);
                return 0;
            }

            if (CallSubListVirtualSlot60(this) != 0) {
                const std::int32_t secondaryPoint = CallSubListResolvePoint_005FE910(this);
                if (!CallSubListSecondaryPositionTest_004D3070(context, secondaryPoint)) {
                    CallSubListResolverSlot124(static_cast<PCSubListResolverSource *>(context->entitySourceAt0C), context->field04, context->field04,
                                               kResolverEvent207, kEventCategory, kNotificationArgumentFive, kNotificationArgumentSix);
                    CallSubListSetAction_005FE2D0(this, kWait);
                    return 0;
                }

                const bool secondCounterValid = context->field24 != nullptr && static_cast<PCSubListCounter *>(context->field24)->countAt04 > 0;
                if (!secondCounterValid) {
                    CallSubListSetAction_005FE2D0(this, kWait);
                    return 0;
                }

                CallSubListResolverSlot124(static_cast<PCSubListResolverSource *>(context->entitySourceAt0C), context->field04, context->field04,
                                           kResolverEvent206, kEventCategory, kNotificationArgumentFive, kNotificationArgumentSix);
                CallSubListSetAction_005FE2D0(this, kWait);
                return 0;
            }

            auto *resolverSource = static_cast<PCSubListResolverSource *>(context->entitySourceAt0C);
            auto *terrainSource = static_cast<PCSubListTerrainSource *>(resolverSource->lookupContextAt8C);
            void *terrain = terrainSource->terrainAt34;
            if (static_cast<std::uint32_t>(m_field20) != kNegativeOneFloatBits) {
                std::int32_t convertedY = CallSubListFloatToInt_006139E4(m_field24_float);
                std::int32_t convertedX = CallSubListFloatToInt_006139E4(m_field20_float);
                const std::uint8_t firstTerrainResult = CallSubListTerrainType_00584E00(terrain, convertedX, convertedY);
                if (firstTerrainResult != kFirstTerminalTerrainResult) {
                    convertedY = CallSubListFloatToInt_006139E4(m_field24_float);
                    convertedX = CallSubListFloatToInt_006139E4(m_field20_float);
                    const std::uint8_t secondTerrainResult = CallSubListTerrainType_00584E00(terrain, convertedX, convertedY);
                    if (secondTerrainResult != kSecondTerminalTerrainResult) {
                        convertedY = CallSubListFloatToInt_006139E4(m_field24_float);
                        convertedX = CallSubListFloatToInt_006139E4(m_field20_float);
                        const std::uint8_t thirdTerrainResult = CallSubListTerrainType_00584E00(terrain, convertedX, convertedY);
                        if (thirdTerrainResult != kThirdTerminalTerrainResult) {
                            CallSubListResolverSlot124(resolverSource, context->field04, context->field04, kResolverEvent207, kEventCategory,
                                                       kNotificationArgumentFive, kNotificationArgumentSix);
                        }
                    }
                }
            } else {
                CallSubListResolverSlot124(resolverSource, context->field04, context->field04, kResolverEvent207, kEventCategory,
                                           kNotificationArgumentFive, kNotificationArgumentSix);
            }

            CallSubListSetAction_005FE2D0(this, kWait);
            return 0;
        }

        case kFailed: {
            auto *context = reinterpret_cast<PCSubListStreamContext *>(m_field8);
            CallSubListContextObjectSlot170(context, context->field04, context->field04, kContextEvent1F9, kEventCategory, kNotificationArgumentFive,
                                            kNotificationArgumentSix);
            CallSubListSetAction_005FE2D0(this, kWait);
            return 3;
        }

        default:
            return 0;
    }
}
