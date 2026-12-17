// Readable 1.0c image target range:
//   0x005FDDF0 through 0x005FDF8F
//
// 0x005FDDF0 is a plain-RET boolean method that always returns false and
// removes eight stack bytes. Its two arguments are ignored.
//
// 0x005FDE00 examines the two stored target pointers at +0x10 and +0x14.
// A target is eligible only when its pointer is non-null and the unsigned byte
// at target +0x48 is greater than or equal to seven. Eligible +0x10 targets
// are passed null through virtual slot +0x54; eligible +0x14 targets are
// passed null through virtual slot +0x58. Ineligible targets remain unchanged.
// PC vtable 0x00649908 places these methods at the observed virtual slots.
// The method always returns true.
//
// 0x005FDE40 repeats 0x005FDE00's two conditional target invalidations. It then
// dereferences +0x34 without a null guard and loads the pointer at collection
// +0x08. A non-null pointer is passed to that object's virtual method at
// +0x10, and that method's boolean return becomes this method's return value.
// A null first pointer causes this method to return whether byte +0x0C equals
// one. No cycle or collection-length guard is present.
//
// 0x005FDE90 and 0x005FDF10 are parallel target setters. They resolve and
// detach an old target only when the old pointer is non-null and differs from
// the proposed target. They compare the stored target with the proposed target
// again after old-target detachment, preserving retail behavior if the detach
// mutates the field. A null proposed target stores -1 in the corresponding
// identifier field. A non-null proposed target stores the dword at proposed
// target +0x04 and invokes proposed target virtual slot +0xCC with this
// SubList's +0x08 context, the low word at +0x04, and zero.
//
// Old-target resolution is delegated to 0x00411460 and follows context +0x08, source +0x0C, and lookup
// context +0x8C. A resolved old target is detached through virtual slot
// +0xD0 with the +0x08 context. All names remain observational.
// Byte-equivalence verification is still pending.

#include "sub_list.h"

namespace {

constexpr std::uint32_t kMinimumInvalidTargetState = 7;
constexpr std::int32_t kNullTargetIdentifier = -1;

struct PCSubListCollection {
    void *vtable;
    void *context;
    void *firstItemAt08;
};

std::int32_t TargetField(void *target) {
    return static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(target));
}

void *TargetPointer(std::int32_t fieldValue) {
    return reinterpret_cast<void *>(static_cast<std::uintptr_t>(fieldValue));
}

bool TargetIsEligibleForInvalidation(void *target) {
    if (target == nullptr) {
        return false;
    }

    auto *storedTarget = static_cast<PCSubListTarget *>(target);
    return storedTarget->stateAt48 >= kMinimumInvalidTargetState;
}

void *ResolveStoredTarget(PCSubListStreamContext *context, std::int32_t identifier) {
    auto *resolverSource = static_cast<PCSubListResolverSource *>(context->entitySourceAt0C);
    return ResolveTargetById_00411460(resolverSource->lookupContextAt8C, identifier);
}

void StoreTarget(std::int32_t &targetField, std::int32_t &identifierField, void *target, void *context, std::uint16_t word04) {
    targetField = TargetField(target);

    if (target == nullptr) {
        identifierField = kNullTargetIdentifier;
        return;
    }

    auto *storedTarget = static_cast<PCSubListTarget *>(target);
    identifierField = static_cast<std::int32_t>(storedTarget->identifier);
    InvokeTargetAttachMethodCC(target, context, word04, 0);
}

} // namespace

bool SubList::ReturnFalseTwoArguments_005FDDF0(void *, void *) {
    return false;
}

bool SubList::InvalidateTargets_005FDE00() {
    if (TargetIsEligibleForInvalidation(TargetPointer(m_field10))) {
        CallSubListSetField10Method_005FDE90(this, nullptr);
    }

    if (TargetIsEligibleForInvalidation(TargetPointer(m_field14))) {
        CallSubListSetField14Method_005FDF10(this, nullptr);
    }

    return true;
}

bool SubList::InvalidateTargetsAndEvaluateCollection_005FDE40() {
    if (TargetIsEligibleForInvalidation(TargetPointer(m_field10))) {
        CallSubListSetField10Method_005FDE90(this, nullptr);
    }

    if (TargetIsEligibleForInvalidation(TargetPointer(m_field14))) {
        CallSubListSetField14Method_005FDF10(this, nullptr);
    }

    auto *collection = reinterpret_cast<PCSubListCollection *>(m_field34);
    if (collection->firstItemAt08 != nullptr) {
        return CallSubListFirstCollectionItemMethod_005FDE40(collection->firstItemAt08);
    }

    return m_fieldC == 1;
}

void SubList::SetField10_005FDE90(void *target) {
    void *currentTarget = TargetPointer(m_field10);

    if (currentTarget != nullptr && currentTarget != target) {
        auto *context = reinterpret_cast<PCSubListStreamContext *>(m_field8);
        void *resolvedTarget = ResolveStoredTarget(context, m_field18);

        if (resolvedTarget != nullptr) {
            InvokeTargetDetachMethodD0(resolvedTarget, m_field8);
        }
    }

    if (TargetPointer(m_field10) == target) {
        return;
    }

    StoreTarget(m_field10, m_field18, target, m_field8, m_field4_short);
}

void SubList::SetField14_005FDF10(void *target) {
    void *currentTarget = TargetPointer(m_field14);

    if (currentTarget != nullptr && currentTarget != target) {
        auto *context = reinterpret_cast<PCSubListStreamContext *>(m_field8);
        void *resolvedTarget = ResolveStoredTarget(context, m_field1C);

        if (resolvedTarget != nullptr) {
            InvokeTargetDetachMethodD0(resolvedTarget, m_field8);
        }
    }

    if (TargetPointer(m_field14) == target) {
        return;
    }

    StoreTarget(m_field14, m_field1C, target, m_field8, m_field4_short);
}