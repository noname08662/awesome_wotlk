#pragma once

#include "ObjectManager/CGUnit_C.h"
#include "Spell/CSpell_C.h"

class CGObject_C;

class CGPlayer_C : public CGUnit_C {
public:
    unk_t _unk_1008[(0x18E0 - 0x1008) / sizeof(unk_t)];
    guid_t loot_target_;  // object whose loot is open or requested, 0 when none

    HOOKKIT_HOOK(canTrackObj, 0x006DCA90, hookkit::Conv::eThiscall, bool, CGPlayer_C*, CGObject_C*);
    // range (unless click-to-move), no-loot form, no loot open, alive, not falling, stunned or charmed
    HOOKKIT_HOOK(canLoot, 0x006D5A60, hookkit::Conv::eThiscall, bool, CGPlayer_C*, const CGObject_C*);
    HOOKKIT_HOOK(canInteract, 0x00729530, hookkit::Conv::eThiscall, bool, CGPlayer_C*, CGUnit_C*);
    // flags, culled, hidden
    HOOKKIT_HOOK(shouldRender, 0x006E0840, hookkit::Conv::eThiscall, void, CGPlayer_C*, uint32_t, int32_t*, int32_t*);

    float skinRangeSq(CGObject_C* object, CGUnit_C* unit) {
        float min_range = 0.0f;
        float max_range = 0.0f;
        CSpell_C::getSpellRange{}(this, CGSpellBook::getSkinningSpell{}(object), &min_range, &max_range, unit);
        return max_range * max_range;
    }
};

static_assert(offsetof(CGPlayer_C, loot_target_) == 0x18E0);
