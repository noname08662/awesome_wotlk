#pragma once

#include <cstddef>

#include "ObjectManager/CGObject_C.h"
#include "ObjectManager/CGUnit_C.h"
#include "ObjectManager/Descriptors.h"
#include "ObjectManager/ObjectManagerEnums.h"
#include "Spell/CGSpellBook.h"

class CGCorpse_C : public CGObject_C {
public:
    CorpseEntry* descriptors_;

    bool canBeLooted() const { return (descriptors_->dynamic_flags & eCorpseDynflagLootable) != 0; }

    bool hasInsignia() {
        return (descriptors_->flags & eCorpseFlagLootable) != 0 && CGSpellBook::getSkinningSpell{}(this) != 0;
    }

    bool canInteract(CGUnit_C* player) { return (canBeLooted() || hasInsignia()) && !player->canAssistCorpse(this); }
};

static_assert(offsetof(CGCorpse_C, descriptors_) == 0xD0);
