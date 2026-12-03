#pragma once

#include "BaseTypes.h"

#include "DB/DBRecords.h"
#include "M2/CM2Model.h"
#include "ObjectManager/CGObject_C.h"
#include "UI/CGPartyInfo.h"

class CGGameObject_C : public CGObject_C {
public:
    GameObjectEntry* descriptors_;

    HOOKKIT_HOOK(getLockRec, 0x0070EF30, hookkit::Conv::eThiscall, LockRec*, CGGameObject_C*);
    HOOKKIT_HOOK(checkForPassiveHighlight, 0x00711210, hookkit::Conv::eThiscall, void, CGGameObject_C*);
    HOOKKIT_HOOK(showLootEffect, 0x0070D080, hookkit::Conv::eThiscall, void, CGGameObject_C*);
    HOOKKIT_HOOK(canUse, 0x0070BA00, hookkit::Conv::eThiscall, bool, CGGameObject_C*);
    HOOKKIT_HOOK(canUseNow, 0x0070BA10, hookkit::Conv::eThiscall, bool, CGGameObject_C*);
    HOOKKIT_HOOK(getInteractDistanceSq, 0x0070BAD0, hookkit::Conv::eThiscall, float, CGGameObject_C*);
    HOOKKIT_HOOK(getPropertyValue, 0x0070B9B0, hookkit::Conv::eThiscall, uint32_t, CGGameObject_C*, uint32_t);
    // spell id, skill value, required skill, key item, lock entry (all optional out): true = player can't open
    HOOKKIT_HOOK(isLocked, 0x0070F160, hookkit::Conv::eThiscall, bool, CGGameObject_C*, int32_t*, int32_t*, int32_t*,
        void**, uint32_t*);

    // property -> data slot, -1 when the type has no such property
    HOOKKIT_HOOK_HANDLE(getPropNum, 0x00746190, hookkit::Conv::eCdecl, int32_t, int32_t, GameobjectPropId);

    LockRec::SkillType gatheringSkill() {
        const LockRec* lock = getLockRec();
        return lock != nullptr ? lock->gatheringSkill() : LockRec::eLockSkillNone;
    }

    bool isGatheringNode() { return gatheringSkill() != LockRec::eLockSkillNone; }

    bool lockedForPlayer() { return isLocked(nullptr, nullptr, nullptr, nullptr, nullptr); }

    bool isSparkling() const { return (descriptors_->dynamic.low & eGameobjectDynflagSparkle) != 0; }

    uint32_t getProperty(GameobjectPropId prop) {
        return getPropertyValue(static_cast<uint32_t>(getPropNum{}(descriptors_->subtype, prop)));
    }

    bool isOthersPartyOnly() {
        return getPropertyValue(eSpellcasterSlotPartyOnly) != 0 && !CGPartyInfo::isInMyGroup(descriptors_->created_by);
    }

    // usable right now and of a type the interact key acts on
    bool canInteract() {
        switch (descriptors_->subtype) {
            case eGameobjectTypeDoor:
            case eGameobjectTypeButton:
            case eGameobjectTypeQuestgiver:
            case eGameobjectTypeChest:
            case eGameobjectTypeBinder:
            case eGameobjectTypeChair:
            case eGameobjectTypeSpellFocus:
            case eGameobjectTypeText:
            case eGameobjectTypeCamera:
            case eGameobjectTypeGoober:
            case eGameobjectTypeFishingnode:
            case eGameobjectTypeSummoningRitual:
            case eGameobjectTypeMailbox:
            case eGameobjectTypeMeetingstone:
            case eGameobjectTypeFlagstand:
            case eGameobjectTypeFlagdrop:
            case eGameobjectTypeBarberChair:
            case eGameobjectTypeGuildBank:
                break;
            case eGameobjectTypeSpellcaster:
                if (isOthersPartyOnly()) { return false; }
                break;
            default:
                return false;
        }
        CM2Model* model = getObjectModel();
        if (model == nullptr || model->isLoaded(0, 0) == 0) { return false; }
        return canUse() && canUseNow();
    }
};
