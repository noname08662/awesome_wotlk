#pragma once

#include <hookkit/hookkit.h>

#include "BaseTypes.h"

namespace raid_info {
HOOKKIT_HOOK_HANDLE(isGuidInMyRaid, 0x005726F0, hookkit::Conv::eCdecl, int, const guid_t*);
}  // namespace raid_info

class CGPartyInfo {
public:
    HOOKKIT_HOOK_HANDLE(isMember, 0x0052C680, hookkit::Conv::eCdecl, int, const guid_t*);

    static bool isInMyGroup(guid_t guid) { return isMember{}(&guid) != 0 || raid_info::isGuidInMyRaid{}(&guid) != 0; }
};
