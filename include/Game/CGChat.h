#pragma once

#include <hookkit/hook.h>

#include <cstdint>

#include "BaseTypes.h"

#include "Lib/Storm.h"
#include "Math/Primitives.h"

class CVar;

// CHAT_MSG_ ids as the chat packet carries them, not the event ids
enum ChatType : int32_t {
    eChatTypeSay = 1,
    eChatTypeParty = 2,
    eChatTypeRaid = 3,
    eChatTypeGuild = 4,
    eChatTypeOfficer = 5,
    eChatTypeYell = 6,
    eChatTypeWhisper = 7,
    eChatTypeWhisperForeign = 8,
    eChatTypeMonsterSay = 12,
    eChatTypeMonsterYell = 14,
    eChatTypeChannel = 17,
    eChatTypeRaidLeader = 39,
    eChatTypeRaidWarning = 40,
    eChatTypeBattleground = 44,
    eChatTypeBattlegroundLeader = 45,
    eChatTypePartyLeader = 51,
};

namespace chat {
inline auto& chat_bubbles = *reinterpret_cast<CVar**>(0x00BD0964);        // chatBubbles
inline auto& chat_bubbles_party = *reinterpret_cast<CVar**>(0x00BD0968);  // chatBubblesParty

// ChatChannels.dbc ids
enum ChatChannelId : int32_t {
    eChannelCustom = 0,
    eChannelGeneral = 1,
    eChannelTrade = 2,
    eChannelLocalDefense = 22,
    eChannelWorldDefense = 23,
    eChannelGuildRecruitment = 25,
    eChannelLookingForGroup = 26,
};

// a joined channel
struct ChatChannel {
    int32_t number;
    char name[128];
    char _unk84[16];
    ChatChannelId zone_channel_id;
    int32_t instance_id;
    int32_t join_pending;
    int32_t _unkA0;
    uint8_t _unkA4;
    uint8_t _unkA5;
    char _padA6[2];
};

static_assert(sizeof(ChatChannel) == 0xA8);

struct ChatColorInfo {
    char name[64];
    ColorRGBA<> color;  // alpha unused
    int32_t _unk44;
    uint8_t name_by_class;
    char _pad49[3];
};

static_assert(sizeof(ChatColorInfo) == 0x4C);

inline auto& channel_colors = *reinterpret_cast<TSGrowableArray<ChatColorInfo>*>(0x00BCF09C);

// bit n = ChatChannels.dbc id n, bit 0 = custom channels (id 0)
constexpr int kBubblesChannelsMax = (1 << chat::eChannelCustom) | (1 << chat::eChannelGeneral) |
    (1 << chat::eChannelTrade) | (1 << chat::eChannelLocalDefense) | (1 << chat::eChannelWorldDefense) |
    (1 << chat::eChannelGuildRecruitment) | (1 << chat::eChannelLookingForGroup);

// out, type
HOOKKIT_HOOK_HANDLE(getChatColor, 0x004FB9C0, hookkit::Conv::eCdecl, ColorBGRA<>*, ColorBGRA<>*, ChatType);
// name, case-insensitive
HOOKKIT_HOOK_HANDLE(getChannelByName, 0x004FDFC0, hookkit::Conv::eCdecl, ChatChannel*, const char*);
// text, type, sender name, language, channel name, target name, chat tag, sender, unk, target, achievement, gm chat,
// bn conversation
HOOKKIT_HOOK_HANDLE(addChatMessage, 0x00509DD0, hookkit::Conv::eCdecl, void, const char*, ChatType, const char*,
    int32_t, const char*, const char*, const char*, guid_t, int32_t, guid_t, int32_t, char, void*);

inline ChatChannel* findChannel(const char* name) {
    return name != nullptr && *name != '\0' ? getChannelByName{}(name) : nullptr;
}

// the color the chat frame prints a message in
inline ColorBGRA<> messageColor(ChatType type, const ChatChannel* channel = nullptr) {
    if (channel != nullptr) {
        if (const auto index = static_cast<uint32_t>(channel->number) - 1; index < channel_colors.count) {
            const ColorRGBA<>& rgb = channel_colors[index].color;
            return {rgb.b, rgb.g, rgb.r};
        }
    }
    ColorBGRA color{};
    getChatColor{}(&color, type);
    return color;
}

inline CVar* bubbleCVar(ChatType type) {
    switch (type) {
        case eChatTypeSay:
        case eChatTypeYell:
        case eChatTypeMonsterSay:
        case eChatTypeMonsterYell:
            return chat_bubbles;
        case eChatTypeParty:
        case eChatTypePartyLeader:
            return chat_bubbles_party;
        default:
            return nullptr;
    }
}
}  // namespace chat
