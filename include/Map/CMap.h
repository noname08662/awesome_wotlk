#pragma once

#include <hookkit/hook.h>

class CMapBaseObj;
struct WorldIntersectHitBuffer;

class CMap {
public:
    // fills a trace's hit buffer from the object it hit
    HOOKKIT_HOOK_HANDLE(
        setHitTestDebug, 0x007A2C60, hookkit::Conv::eCdecl, void, WorldIntersectHitBuffer*, CMapBaseObj*);
};
