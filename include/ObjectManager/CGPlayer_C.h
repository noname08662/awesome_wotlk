#pragma once

#include "ObjectManager/CGUnit_C.h"

class CGObject_C;

class CGPlayer_C : public CGUnit_C {
public:
    HOOKKIT_HOOK(canTrackObj, 0x006DCA90, hookkit::Conv::eThiscall, bool, CGPlayer_C*, CGObject_C*);
    HOOKKIT_HOOK(canInteract, 0x00729530, hookkit::Conv::eThiscall, bool, CGPlayer_C*, CGUnit_C*);
    // flags, culled, hidden
    HOOKKIT_HOOK(shouldRender, 0x006E0840, hookkit::Conv::eThiscall, void, CGPlayer_C*, uint32_t, int32_t*, int32_t*);
};
