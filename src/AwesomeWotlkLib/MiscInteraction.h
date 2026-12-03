#pragma once

#include <corecrt_math_defines.h>
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <type_traits>
#include <utility>

#include "include/DB/ClientDB.h"
#include "include/DB/DBRecords.h"
#include "include/Game/CGGameUI.h"
#include "include/Lib/Storm.h"
#include "include/M2/CM2Model.h"
#include "include/Math/Primitives.h"
#include "include/ObjectManager/CGCorpse_C.h"
#include "include/ObjectManager/CGGameObject_C.h"
#include "include/ObjectManager/CGPlayer_C.h"
#include "include/ObjectManager/DescriptorsEnums.h"
#include "include/ObjectManager/ObjectManager.h"
#include "include/ObjectManager/ObjectManagerEnums.h"
#include "include/Spell/CSpell_C.h"

namespace misc_interaction {
inline constexpr DWORD kCandidateScanIntervalMs = 100;
inline constexpr float kScanRangeSq = 400.0f;  // 20 yards
inline constexpr float kCorpseLootRangeSq = 25.0f;

inline constexpr auto kInteractTypemask =
    static_cast<TypeMask>(eTypemaskGameobject | eTypemaskUnit | eTypemaskCorpse);

// explicit /interact [@unit] ignores the mask
enum InteractKind : uint32_t {
    eInteractLoot = 1u << 0,     // corpses with loot
    eInteractSkin = 1u << 1,     // corpses left to skin, or to gather herbs, ore or parts from
    eInteractQuest = 1u << 2,    // quest givers, NPC or object, with a quest to take or turn in
    eInteractVendor = 1u << 3,   // vendors and repairers
    eInteractTrainer = 1u << 4,  // trainers
    eInteractFlightMaster = 1u << 5,
    eInteractService = 1u << 6,  // innkeepers, auctioneers, stable masters, battlemasters, spirit healers, guild NPCs
    eInteractStorage = 1u << 7,  // mailboxes, bankers and guild banks
    eInteractTalk = 1u << 8,     // NPCs with none of the roles above: gossip only, quest givers with nothing to offer
    eInteractRide = 1u << 9,     // vehicles and other spell-click NPCs, players' passenger mounts
    eInteractChest = 1u << 10,
    eInteractHerb = 1u << 11,
    eInteractOre = 1u << 12,
    eInteractLocked = 1u << 13,        // modifier: chests, nodes and corpses the player can't open or skin yet count
    eInteractQuestObject = 1u << 14,   // objects sparkling for one of the player's quests
    eInteractBobber = 1u << 15,        // the player's own fishing bobber
    eInteractPortal = 1u << 16,        // objects whose spell teleports
    eInteractSpellObject = 1u << 17,   // feasts, soulwells, refreshment tables, summoning portals, meeting stones
    eInteractChair = 1u << 18,         // chairs, benches, barber chairs
    // flags and enemy players' insignia and bones anywhere; inside a battleground every object without a kind above
    eInteractBattleground = 1u << 19,
    eInteractObject = 1u << 20,        // doors, levers, plaques, cinematic cameras and every other usable object
};

inline constexpr uint32_t kInteractMaskAll = (eInteractObject << 1) - 1;

inline constexpr uint32_t kVendorNpcFlags = eUnitNPCFlagVendor | eUnitNPCFlagVendorAmmo | eUnitNPCFlagVendorFood |
    eUnitNPCFlagVendorPoison | eUnitNPCFlagVendorReagent | eUnitNPCFlagRepair;
inline constexpr uint32_t kTrainerNpcFlags =
    eUnitNPCFlagTrainer | eUnitNPCFlagTrainerClass | eUnitNPCFlagTrainerProfession;
inline constexpr uint32_t kServiceNpcFlags = eUnitNPCFlagSpirithealer | eUnitNPCFlagSpiritguide |
    eUnitNPCFlagInnkeeper | eUnitNPCFlagPetitioner | eUnitNPCFlagTabarddesigner | eUnitNPCFlagBattlemaster |
    eUnitNPCFlagAuctioneer | eUnitNPCFlagStablemaster;
inline constexpr uint32_t kStorageNpcFlags = eUnitNPCFlagBanker | eUnitNPCFlagGuildBanker | eUnitNPCFlagMailbox;
inline constexpr uint32_t kRideNpcFlags = eUnitNPCFlagSpellclick | eUnitNPCFlagPlayerVehicle;

struct InteractConfig {
    bool highlight = true;
    bool cone = true;           // interactionMode 1
    float cone_cos_sq = 0.75f;  // cos^2 of half interactionAngle (60 -> 30 degrees)
    uint32_t mask = kInteractMaskAll;

    void setAngle(int degrees) {
        const float half = static_cast<float>(std::clamp(degrees, 1, 179)) * 0.5f;
        const float c = std::cos(half * static_cast<float>(M_PI / 180.0));
        cone_cos_sq = c * c;
    }
};

inline constinit InteractConfig config{};

struct CycleStamp {
    guid_t guid;
    uint32_t stamp;

    static uint32_t find(const TSGrowableArray<CycleStamp>& stamps, guid_t guid) {
        const CycleStamp* it = std::ranges::find(stamps, guid, &CycleStamp::guid);
        return it != stamps.end() ? it->stamp : 0;
    }

    static void assign(TSGrowableArray<CycleStamp>& stamps, guid_t guid, uint32_t stamp) {
        if (CycleStamp* it = std::ranges::find(stamps, guid, &CycleStamp::guid); it != stamps.end()) {
            it->stamp = stamp;
        } else {
            stamps.push_back({.guid = guid, .stamp = stamp});
        }
    }

    static void prune(TSGrowableArray<CycleStamp>& stamps) {
        stamps.erase_if([](const CycleStamp& entry) {
            return object_mgr::get<CGObject_C>(entry.guid, kInteractTypemask) == nullptr;
        });
    }
};

struct InteractTarget {
    uint32_t kinds = 0;
    bool is_loot = false;
};

struct InteractState {
    guid_t request = 0;              // one-shot interaction queued from Lua
    bool request_cycles = false;     // request is the candidate: stamp it so the next press moves on
    bool candidate_pending = false;  // a press with the highlight off: scan, then queue the candidate
    guid_t candidate = 0;            // valid interact target the next press goes to
    guid_t highlighted = 0;          // candidate currently showing the interact highlight (in range, cvar on)
    DWORD last_scan_tick = 0;
    uint32_t cycle_counter = 0;
    // targets already interacted with; dropped once the object is gone
    TSGrowableArray<CycleStamp> cycle_stamps{.chunk = 8};

    void reset() {
        request = 0;
        request_cycles = false;
        candidate_pending = false;
        candidate = 0;
        highlighted = 0;
        last_scan_tick = 0;
        cycle_counter = 0;
        cycle_stamps.clear();
    }

    void queue(guid_t guid, bool cycles = false) {
        if (guid == 0) { return; }
        request = guid;
        request_cycles = cycles;
        candidate_pending = false;
    }

    // with the highlight on, the press goes to the candidate on screen
    void queueCandidate() {
        if (config.highlight) {
            queue(candidate, true);
        } else {
            request = 0;
            candidate_pending = true;
        }
    }

    void rescanSoon() { last_scan_tick = GetTickCount() - kCandidateScanIntervalMs; }

    void stampInteracted(guid_t guid) {
        CycleStamp::assign(cycle_stamps, guid, ++cycle_counter);
        rescanSoon();
    }

    void onHighlightToggled() {
        if (config.highlight) {
            rescanSoon();
        } else {
            setHighlighted(0);
        }
    }

    // every frame
    void update() {
        if (config.highlight) {
            if (DWORD now = GetTickCount(); now - last_scan_tick >= kCandidateScanIntervalMs) {
                last_scan_tick = now;
                if (scan()) { setHighlighted(candidate); }
            }
        } else if (candidate_pending && scan()) {
            queue(candidate, true);
        }
        candidate_pending = false;
        processRequest();
    }

    void processRequest() {
        if (request == 0) { return; }
        if (auto* object = object_mgr::get<CGObject_C>(request, kInteractTypemask)) {
            if (request_cycles) { stampInteracted(request); }
            object->onRightClick();
        }
        request = 0;
    }

    bool scan();
    void setHighlighted(guid_t guid);

    void onHighlightHidden(CGObject_C* object, CGObject_C::HighlightType highlight_type) const {
        if (highlight_type != CGObject_C::eHighlightTypeInteract && highlighted != 0 &&
            object->getGuid() == highlighted) {
            dimHighlight(object);
        }
    }

    static InteractTarget classify(CGObject_C* object, CGPlayer_C* player, bool in_battleground);
    static bool isValidTarget(CGObject_C* object, CGPlayer_C* player, float distance_sq, bool is_loot);

    static void dimHighlight(CGObject_C* object) {
        if ((object->highlight_mask_ & CGObject_C::eHighlightMaskNative) != 0) { return; }
        if (CM2Model* model = object->getObjectModel()) { model->emissive_color_ *= 0.8f; }
    }
};

static_assert(std::is_trivially_destructible_v<InteractState>);
inline constinit InteractState interact{};

// picks the candidate; false when there is no world or player to scan from
inline bool InteractState::scan() {
    if (!game_ui::isInWorld()) { return false; }
    auto* player = object_mgr::get<CGPlayer_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
    if (player == nullptr) { return false; }

    CycleStamp::prune(cycle_stamps);

    struct CycleEntry {
        guid_t guid = 0;
        uint32_t stamp = UINT32_MAX;
        float distance_sq = kScanRangeSq;

        [[nodiscard]]
        auto key() const {
            return std::pair{stamp, distance_sq};
        }
    };

    CycleEntry best_loot;
    CycleEntry nearest_other;

    const guid_t player_guid = player->getGuid();
    Vec3f pos_player{};
    player->getPosition(pos_player);

    const uint32_t mask = config.mask;
    const bool cone = config.cone;
    const float cone_cos_sq = config.cone_cos_sq;
    const float facing = player->getFacing();
    const float face_x = std::cos(facing);
    const float face_y = std::sin(facing);

    const auto* map = client_db::getRowById<MapRec>("map", game_ui::current_map_id);
    const bool in_battleground = map != nullptr && map->instance_type == MapRec::kInstanceBattleground;

    // cos > 0 (half angle under 90), so dot / |d| >= cos is dot > 0 && dot^2 >= cos^2 |d|^2
    auto in_cone = [&](CGObject_C* object) {
        Vec3f pos_object{};
        object->getPosition(pos_object);
        const float dx = pos_object.x - pos_player.x;
        const float dy = pos_object.y - pos_player.y;
        const float dot = dx * face_x + dy * face_y;
        return dot > 0.0f && dot * dot >= cone_cos_sq * (dx * dx + dy * dy);
    };

    object_mgr::enumObjects([&](guid_t guid) {
        if (guid == player_guid) { return true; }
        auto* object = object_mgr::get<CGObject_C>(guid, kInteractTypemask);
        if (object == nullptr) { return true; }

        auto distance_sq = static_cast<float>(object->getDistanceToPosSq(&pos_player));
        if (distance_sq == 0.0f || distance_sq > kScanRangeSq) { return true; }

        const InteractTarget target = classify(object, player, in_battleground);
        if ((target.kinds & mask) == 0) { return true; }

        const bool is_loot = target.is_loot;
        CycleEntry entry{.guid = guid, .stamp = CycleStamp::find(cycle_stamps, guid), .distance_sq = distance_sq};
        if (is_loot ? entry.key() > best_loot.key() : distance_sq > nearest_other.distance_sq) { return true; }

        if (cone && !in_cone(object)) { return true; }
        if (!isValidTarget(object, player, distance_sq, is_loot)) { return true; }

        (is_loot ? best_loot : nearest_other) = entry;
        return true;
    });

    candidate = nearest_other.key() < best_loot.key() ? nearest_other.guid : best_loot.guid;
    return true;
}

inline void InteractState::setHighlighted(guid_t guid) {
    if (highlighted == guid) { return; }
    if (highlighted != 0) {
        if (auto* old_obj = object_mgr::get<CGObject_C>(highlighted, kInteractTypemask)) {
            old_obj->hideHighlightType(CGObject_C::eHighlightTypeInteract);
        }
    }
    highlighted = guid;
    if (highlighted != 0) {
        if (auto* new_obj = object_mgr::get<CGObject_C>(highlighted, kInteractTypemask)) {
            new_obj->showHighlightType(CGObject_C::eHighlightTypeInteract);
            dimHighlight(new_obj);
        }
    }
}

inline bool castsTeleport(uint32_t spell_id) {
    SpellRec spell{};
    if (!SpellRec::getRecord(spell_id, &spell)) { return false; }
    if (spell.hasEffect(SpellRec::eEffectTeleportUnits)) { return true; }
    for (size_t i = 0; i < std::size(spell.effect); ++i) {
        if (spell.effect[i] != SpellRec::eEffectTriggerSpell) { continue; }
        SpellRec triggered{};
        if (SpellRec::getRecord(spell.effect_trigger_spell[i], &triggered) &&
            triggered.hasEffect(SpellRec::eEffectTeleportUnits)) {
            return true;
        }
    }
    return false;
}

inline uint32_t portalOr(CGGameObject_C* go, uint32_t other) {
    const uint32_t mask = config.mask;
    if (((mask & eInteractPortal) != 0) == ((mask & other) != 0)) { return other; }
    return castsTeleport(go->getProperty(eGameobjectPropSpell)) ? eInteractPortal : other;
}

inline uint32_t npcKinds(CGUnit_C* unit) {
    const auto flags = unit->getValue<uint32_t>(eUnitNpcFlags);
    if (flags == 0) { return 0; }

    uint32_t kinds = 0;
    if ((flags & eUnitNPCFlagQuestgiver) != 0 && unit->hasQuestForPlayer()) { kinds |= eInteractQuest; }
    if ((flags & kVendorNpcFlags) != 0) { kinds |= eInteractVendor; }
    if ((flags & kTrainerNpcFlags) != 0) { kinds |= eInteractTrainer; }
    if ((flags & eUnitNPCFlagFlightmaster) != 0) { kinds |= eInteractFlightMaster; }
    if ((flags & kServiceNpcFlags) != 0) { kinds |= eInteractService; }
    if ((flags & kStorageNpcFlags) != 0) { kinds |= eInteractStorage; }
    if ((flags & kRideNpcFlags) != 0) { kinds |= eInteractRide; }
    return kinds != 0 ? kinds : eInteractTalk;
}

inline InteractTarget InteractState::classify(CGObject_C* object, CGPlayer_C* player, bool in_battleground) {
    if (object->type_id_ == eTypeidPlayer) {
        auto* unit = object->as<CGUnit_C>();
        if (unit->canRemoveInsignia(player)) { return {.kinds = eInteractBattleground, .is_loot = true}; }
        return {.kinds = npcKinds(unit)};  // mounts
    }
    if (object->type_id_ == eTypeidCorpse) {
        if (object->as<CGCorpse_C>()->canInteract(player)) { return {.kinds = eInteractBattleground, .is_loot = true}; }
        return {};
    }
    if (object->type_id_ == eTypeidUnit) {
        auto* unit = object->as<CGUnit_C>();
        // a corpse with loot opens its loot even when it can be skinned too
        if (unit->isLootable()) { return {.kinds = eInteractLoot, .is_loot = true}; }
        if (unit->canSkin()) { return {.kinds = eInteractSkin, .is_loot = true}; }
        return {.kinds = npcKinds(unit)};
    }
    if (object->type_id_ != eTypeidGameobject) { return {}; }

    auto* go = object->as<CGGameObject_C>();
    const bool sparkling = go->isSparkling();
    switch (go->descriptors_->subtype) {
        case eGameobjectTypeChest:
            switch (go->gatheringSkill()) {
                case LockRec::eLockSkillHerbalism:
                    return {.kinds = eInteractHerb};
                case LockRec::eLockSkillMining:
                    return {.kinds = eInteractOre};
                default:
                    return {.kinds = sparkling ? eInteractQuestObject : eInteractChest, .is_loot = true};
            }
        case eGameobjectTypeQuestgiver:
            if (go->hasQuestForPlayer()) { return {.kinds = eInteractQuest}; }
            break;
        case eGameobjectTypeFishingnode:
            return {.kinds = eInteractBobber};
        case eGameobjectTypeSpellcaster:
            return {.kinds = portalOr(go, eInteractSpellObject)};
        case eGameobjectTypeSummoningRitual:
        case eGameobjectTypeMeetingstone:
            return {.kinds = eInteractSpellObject};
        case eGameobjectTypeChair:
        case eGameobjectTypeBarberChair:
            return {.kinds = eInteractChair};
        case eGameobjectTypeMailbox:
        case eGameobjectTypeGuildBank:
            return {.kinds = eInteractStorage};
        case eGameobjectTypeFlagstand:
        case eGameobjectTypeFlagdrop:
            return {.kinds = eInteractBattleground};
        default:
            break;
    }
    if (sparkling) { return {.kinds = eInteractQuestObject}; }
    if (in_battleground) { return {.kinds = eInteractBattleground}; }  // banners and the like are goobers
    if (go->descriptors_->subtype == eGameobjectTypeGoober) { return {.kinds = portalOr(go, eInteractObject)}; }
    return {.kinds = eInteractObject};
}

inline bool InteractState::isValidTarget(CGObject_C* object, CGPlayer_C* player, float distance_sq, bool is_loot) {
    if (object->type_id_ == eTypeidGameobject) {
        auto* go = object->as<CGGameObject_C>();
        if (!go->canInteract()) { return false; }
        return go->descriptors_->subtype != eGameobjectTypeChest || (config.mask & eInteractLocked) != 0 ||
            !go->lockedForPlayer();
    }
    if (object->type_id_ == eTypeidCorpse) {
        auto* corpse = object->as<CGCorpse_C>();
        if (!corpse->canBeLooted()) { return distance_sq <= player->skinRangeSq(corpse, nullptr); }
        return distance_sq <= kCorpseLootRangeSq &&
            (player->canLoot(corpse) || player->loot_target_ == corpse->getGuid());
    }
    if (object->type_id_ != eTypeidUnit && object->type_id_ != eTypeidPlayer) { return false; }

    auto* unit = object->as<CGUnit_C>();
    if (is_loot && object->type_id_ == eTypeidPlayer) { return distance_sq <= player->skinRangeSq(unit, unit); }
    if (distance_sq > unit->getInteractDistanceSq()) { return false; }
    if (is_loot) {
        if (unit->isLootable()) {
            return player->canLoot(unit) || player->loot_target_ == unit->getGuid();
        }
        return (config.mask & eInteractLocked) != 0 || unit->skinningSkillMet();
    }
    if (object->type_id_ == eTypeidPlayer && !unit->canBeSpellClickedByLocalPlayer(player)) { return false; }
    return player->canInteract(unit);
}
}  // namespace misc_interaction
