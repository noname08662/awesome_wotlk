#pragma once

#include <hookkit/hookkit.h>

#include <cstdint>

class CGObject_C;

class CGSpellBook {
public:
    HOOKKIT_HOOK_HANDLE(getSkinningSpell, 0x0053BCE0, hookkit::Conv::eCdecl, uint32_t, CGObject_C*);
};
