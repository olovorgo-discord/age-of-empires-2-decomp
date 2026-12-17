// Readable 1.0c image target range:
//   0x005FDF90 through 0x005FE06F
//
// 0x005FDF90 is virtual slot 17 at vtable offset +0x44 and corresponds to the
// PlayStation 2 SubList target-notification method func_0013C0D0. It receives
// one four-byte world argument. If +0x30 or the master-object header at world `+0xFC` is null, it sends null current and record values
// through this slot and through the +0x34 collection's virtual slot +0x1C. The collection pointer is not checked for null.
//
// A non-null +0x30 and header search backwards from the signed 16-bit count at header +0x08. The current master identifier is the
// 16-bit value at +0x06. If
// no record matches, the method returns without any event dispatch or +0x30
// mutation. A signed count of zero or less also returns without dispatch.
//
// On a match, the player field at +0x10 is compared with four candidate dwords
// at record +0x34, +0x38, +0x3C, and +0x40. Retail retains the last loaded candidate even when no candidate equals the player
// field. Consequently, a
// non-zero +0x40 still produces a player notification through virtual slot
// +0x4C when all comparisons miss. A zero retained value suppresses only the
// player notification. This object's event at +0x44 and the collection's event
// at +0x1C then receive world, old +0x30, and matched record, in that order,
// and +0x30 is replaced by the matched record.
//
// All names remain observational. Byte-equivalence verification is still pending.

#include "sub_list.h"

#include <cstddef>

void SubList::UpdateMaster_005FDF90(void *world) {
    void *currentMaster = m_field30;

    if (currentMaster == nullptr) {
        CallSubListEventMethod44_005FDF90(this, world, nullptr, nullptr);
        CallSubListCollectionEventMethod1C_005FDF90(m_field34, world, nullptr, nullptr);
        return;
    }

    auto *masterObjects = reinterpret_cast<PCSubListMasterWorld *>(world)->masterObjectsAtFC;
    if (masterObjects == nullptr) {
        CallSubListEventMethod44_005FDF90(this, world, nullptr, nullptr);
        CallSubListCollectionEventMethod1C_005FDF90(m_field34, world, nullptr, nullptr);
        return;
    }

    const std::int32_t lastIndex = static_cast<std::int32_t>(masterObjects->countAt08) - 1;
    if (lastIndex < 0) {
        return;
    }

    const auto *currentMasterBytes = reinterpret_cast<const unsigned char *>(currentMaster);
    const std::uint16_t currentIdentifier =
        *reinterpret_cast<const std::uint16_t *>(currentMasterBytes + offsetof(PCSubListMasterRecord, identifierAt06));

    std::int32_t index = lastIndex;
    PCSubListMasterRecord *record = nullptr;
    while (true) {
        record = masterObjects->recordsAt04[index];
        if (record->identifierAt06 == currentIdentifier) {
            break;
        }

        --index;
        if (index < 0) {
            return;
        }
    }

    if (index < 0) {
        return;
    }

    auto *player = reinterpret_cast<PCSubListPlayer *>(m_field8);
    std::int32_t notification = record->candidateAt34;
    if (player->targetTypeAt10 != notification) {
        notification = record->candidateAt38;
        if (player->targetTypeAt10 != notification) {
            notification = record->candidateAt3C;
            if (player->targetTypeAt10 != notification) {
                notification = record->candidateAt40;
            }
        }
    }

    if (notification != 0) {
        CallPlayerNotificationMethod4C_005FDF90(player, notification);
    }

    CallSubListEventMethod44_005FDF90(this, world, currentMaster, record);
    CallSubListCollectionEventMethod1C_005FDF90(m_field34, world, currentMaster, record);
    m_field30 = record;
}