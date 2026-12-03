#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

#include "BaseTypes.h"
#include "Constants.h"

#include "Character/CCharacterComponent.h"
#include "DB/ClientDB.h"
#include "DB/DBRecords.h"
#include "FX/CEffect.h"
#include "FX/CMissile.h"
#include "Game/CGChat.h"
#include "Game/CGGameUI.h"
#include "M2/CM2Model.h"
#include "M2/CM2Scene.h"
#include "Movement/CMovement.h"
#include "ObjectManager/CGObject_C.h"
#include "ObjectManager/ObjectManager.h"
#include "ObjectManager/ObjectManagerEnums.h"
#include "Spell/CGSpellBook.h"
#include "UI/CGChatBubbleFrame.h"
#include "Widget/CSimpleCamera.h"

class CDataStore;
class CGCorpse_C;
class CGWorldFrame;
class CGChatBubbleFrame;
class CGNamePlateFrame;
struct VehicleRec;
struct VehicleSeatRec;

class CGUnit_C : public CGObject_C {
public:
    inline static auto& friendly_reach_added_dist = *reinterpret_cast<float*>(0x009E8D2C);
    inline static auto& default_interact_dist = *reinterpret_cast<float*>(0x00AC8A68);

    struct BattlegroundData {
        uint32_t instance_id;
        uint32_t map_id;
        unk_t unk_08;
        unk_t unk_0C;
        unk_t unk_10;
        unk_t unk_14;
        unk_t unk_18;
        unk_t unk_1C;
        uint32_t team_id;
    };

    virtual void nullsub66(int);                          // 66
    virtual void nullsub67(int);                          // 67
    virtual void nullsub68(int);                          // 68
    virtual void nullsub69(int);                          // 69
    virtual void* playUnitSound(int sound_id, int);       // 70
    virtual void* playFoleySound();                       // 71
    virtual int virtFC();                                 // 72
    virtual int stubReturnZero();                         // 73
    virtual bool isUnitFlagSet();                         // 74
    virtual void* getVirtualItem(int slot, char);         // 75
    virtual int getItemDisplayInfoRecord(int, uint8_t*);  // 76
    virtual int getVirtualItemDisplayId(int slot);        // 77
    virtual int updateVisualAttachment();                 // 78
    virtual int getSpellRank(int spell_id);               // 79
    virtual void* getDefenseSkillRank(void*, void*);      // 80
    virtual void* getAttackSkillRank(int, void*, void*);  // 81
    virtual int combatCalcHelper(int);                    // 82
    virtual double virt128();                             // 83

    enum SpellVisualKitEffectType : uint32_t {
        eEffectModelAttachment = 0x0,
        eEffectSound = 0x1,
        eEffectCameraShake = 0x2,
        eEffectLightingTint = 0x3,
        eEffectWorldEffect = 0x4,
        eEffectModelFlash = 0x5,
        eEffectFade = 0x6,
        eEffectAlphaFade = 0x7,
        eEffectHostileVisual = 0x8,
        eEffectWeaponTrail = 0x9,
        eEffectNone = 0xA,
        eNumEffects = 0xA,
    };

    enum AnimStateFlags : uint32_t {
        eAnimStateCastNotInterruptible = 0x8,
    };

    struct VirtualItemPackedAttributes {
        uint8_t class_id;
        uint8_t subclass_id;
        uint8_t sound_override_subclass_id;
        uint8_t material;
        uint8_t inventory_type;
        uint8_t unk0;
        uint8_t sheathe_type;
        uint8_t unk1;
    };

    struct UnitThreat {
        TSLink<UnitThreat> link;
        TSHashObject<UnitThreat> hash_obj;
        guid_t guid;
    };

    static_assert(sizeof(UnitThreat) == 0x28);

    struct AuraData {
        unk_t pad[6];
    };

    static_assert(sizeof(AuraData) == 0x18);

    union UnitAuraData {
        AuraData auras_inline[16];
        TSGrowableArray<AuraData> auras;
    };

    struct SortedAuraInfo {
        uint32_t aura_index;
        uint32_t spell_id;
    };

    static_assert(sizeof(SortedAuraInfo) == 0x8);

    union UnitAurasSorted {
        SortedAuraInfo auras_sorted_inline[16];
        TSGrowableArray<SortedAuraInfo> auras_sorted;
    };

    union UnitSpellIds {
        uint32_t ids_inline[16];
        TSGrowableArray<uint32_t> ids;
    };

    union UnitSpellVisuals {
        SpellVisualKitEffectType visuals_inline[12];
        TSGrowableArray<SpellVisualKitEffectType> visuals;
    };

    struct DelayedSpellVisualKit {
        unk_t pad[12];
    };

    UnitEntry* descriptors_;
    unk_t _unk_D4;
    CUnitMovement* movement_ptr_;
    TSExplicitList<void> lists_[142];
    uint32_t _lists_end;
    CUnitMovement movement_;
    unk_t _movement_and_sound[37];
    CreatureCache* creature_cache_;
    CreatureDisplayInfoRec* creature_display_info_rec_;
    CreatureDisplayInfoExtraRec* creature_display_info_extra_rec_;
    CreatureModelDataRec* creature_model_data_rec_;
    CreatureSoundDataRec* creature_sound_data_rec_;
    CreatureSoundDataRec* _unused_sound_rec;
    UnitBloodLevelsRec* unit_blood_levels_rec_;
    CEffect* effect_;
    CEffect* effect2_;
    CMissile* missle_;
    unk_t _unk_980[3];
    uint32_t virtual_weap_display_info_id_[3];
    VirtualItemPackedAttributes virtual_weap_attributes_[3];
    unk_t _unk_9BC;
    uint32_t mount_display_id_;
    unk_t _unk_9C4[27];
    uint32_t creature_flags_;
    AnimStateFlags anim_state_flags_;
    uint32_t model_flags_;
    uint32_t _unk_A3C[8];
    int8_t spell_flag_;
    char _pad[3];
    uint32_t spell_row_id_;
    uint32_t cast_school_immunities_;
    uint32_t cast_mechanic_immunities_;
    uint32_t cast_spell_id_;
    guid_t cast_target_guid_;
    uint32_t cast_start_time_;
    uint32_t cast_end_time_;
    uint32_t channel_spell_id_;
    uint32_t channel_start_time_;
    uint32_t channel_end_time_;
    uint32_t _unk_A8C;
    uint32_t _unk_A90[4];
    float smooth_facing_;
    float smooth_facing_velocity_;
    uint32_t _unk_AA8[25];
    float selection_radius_;
    uint32_t _unk_B10[12];
    CM2Model* _model_B4C;
    CM2Model* _model_B44;
    unk_t _unk_B48;
    CCharacterComponent* comp_;
    unk_t _unk_B50[58];
    CGNamePlateFrame* nameplate_;
    CGChatBubbleFrame* chat_bubble_;
    unk_t _unk_C40[4];
    UnitAuraData auras_;
    uint32_t auras_count_;
    UnitAurasSorted buffs_;
    uint32_t buffs_count_;
    UnitAurasSorted debuffs_;
    uint32_t debuffs_count_;
    UnitSpellIds ids_;
    uint32_t ids_count_;
    UnitSpellVisuals visuals_;
    DelayedSpellVisualKit* delayed_visuals_;
    uint32_t delayed_visuals_count_;
    uint32_t visual_fx_token_;
    void* vehicle_;
    void* passenger_;
    void* vehicle_cam_;
    unk_t _unk_F68[16];
    CM2Model* _unk_model;
    unk_t _unk_FAC[13];
    TSHashTable<UnitThreat> threat_tsht_;

    HOOKKIT_HOOK(getShapeshiftFormId, 0x0071AF70, hookkit::Conv::eThiscall, ShapeshiftForm, CGUnit_C*);
    HOOKKIT_HOOK(getCreatureRank, 0x00718A00, hookkit::Conv::eThiscall, CreatureRank, CGUnit_C*);
    HOOKKIT_HOOK(getUnitReaction, 0x007251C0, hookkit::Conv::eThiscall, UnitReaction, CGUnit_C*, CGUnit_C*);
    HOOKKIT_HOOK(canAssist, 0x007293D0, hookkit::Conv::eThiscall, bool, CGUnit_C*, CGUnit_C*, char);
    HOOKKIT_HOOK(canAssistCorpse, 0x0071F890, hookkit::Conv::eThiscall, bool, CGUnit_C*, const CGCorpse_C*);
    HOOKKIT_HOOK(canAttack, 0x00729A70, hookkit::Conv::eThiscall, bool, CGUnit_C*, CGUnit_C*);
    HOOKKIT_HOOK(canBeSpellClickedByLocalPlayer, 0x00723050, hookkit::Conv::eThiscall, bool, CGUnit_C*, CGUnit_C*);
    // canAttack without its mount and possession gates
    HOOKKIT_HOOK(canAttackAny, 0x00729740, hookkit::Conv::eThiscall, bool, CGUnit_C*, CGUnit_C*);
    // same faction group, neither charmed, can't attack
    HOOKKIT_HOOK(isSameSideFriend, 0x00729B30, hookkit::Conv::eThiscall, bool, CGUnit_C*, CGUnit_C*);
    // enum all visible units
    HOOKKIT_HOOK(updateReaction, 0x0071F8F0, hookkit::Conv::eThiscall, int, CGUnit_C*, char);
    HOOKKIT_HOOK(hideNamePlate, 0x00725840, hookkit::Conv::eThiscall, CGNamePlateFrame*, CGUnit_C*);
    HOOKKIT_HOOK(setNamePlateFocus, 0x007271D0, hookkit::Conv::eCdecl, void, Vec3f*);
    HOOKKIT_HOOK(getName, 0x0072A000, hookkit::Conv::eThiscall, const char*, CGUnit_C*, void*, char);
    HOOKKIT_HOOK(getMissleTargetPos, 0x0071A720, hookkit::Conv::eThiscall, int, CGUnit_C*, Vec3f*);
    HOOKKIT_HOOK(isVisible, 0x00715720, hookkit::Conv::eThiscall, bool, CGUnit_C*, CGWorldFrame*, Vec3f*);
    HOOKKIT_HOOK(applyAlpha, 0x0071AC30, hookkit::Conv::eThiscall, void, CGUnit_C*, uint32_t);
    HOOKKIT_HOOK(chatBubbleShow, 0x00720010, hookkit::Conv::eThiscall, void, CGUnit_C*, ChatType, const char*);
    HOOKKIT_HOOK(chatBubbleRemove, 0x007157E0, hookkit::Conv::eThiscall, void, CGUnit_C*);
    HOOKKIT_HOOK(getStandBox, 0x0071ED80, hookkit::Conv::eThiscall, AaBox*, CGUnit_C*, AaBox*);
    HOOKKIT_HOOK(getCanFly, 0x0071B810, hookkit::Conv::eThiscall, uint32_t, CGUnit_C*);
    // vehicle, seat, start time, end time
    HOOKKIT_HOOK(vehiclePassengerUpdateWorldCameraState, 0x0074C0E0, hookkit::Conv::eThiscall, void, CGUnit_C*,
        const VehicleRec*, const VehicleSeatRec*, uint32_t, uint32_t);
    // works out eAnimStateCastNotInterruptible for a cast of the spell, returns the new bit
    HOOKKIT_HOOK(processCastNotInterruptible, 0x007262E0, hookkit::Conv::eThiscall, bool, CGUnit_C*, const SpellRec*);
    // the bit, false while the active player has no interrupt or silence at all
    HOOKKIT_HOOK(isCastNotInterruptible, 0x0071AB20, hookkit::Conv::eThiscall, bool, CGUnit_C*);
    // spell, target, cast time
    HOOKKIT_HOOK(setUICastingSpell, 0x0072AB60, hookkit::Conv::eThiscall, void, CGUnit_C*, int, const guid_t*, int);
    // spell, duration
    HOOKKIT_HOOK(setUIChannelSpell, 0x0072AD20, hookkit::Conv::eThiscall, void, CGUnit_C*, int, int);
    // spell, target, start time, end time
    HOOKKIT_HOOK(setUICastingDirect, 0x0072AC50, hookkit::Conv::eThiscall, void, CGUnit_C*, int, const guid_t*,
        uint32_t, uint32_t);
    // spell, start time, end time
    HOOKKIT_HOOK(setUIChannelDirect, 0x0072AE00, hookkit::Conv::eThiscall, void, CGUnit_C*, int, uint32_t, uint32_t);
    // aura packet, update all
    HOOKKIT_HOOK(onAuraUpdate, 0x0072F5D0, hookkit::Conv::eThiscall, void, CGUnit_C*, CDataStore*, int);
    // time
    HOOKKIT_HOOK(updateSpellCastBars, 0x00720E50, hookkit::Conv::eThiscall, void, CGUnit_C*, uint32_t);
    HOOKKIT_HOOK(stopNamePlateSpellbar, 0x00715B20, hookkit::Conv::eThiscall, void, CGUnit_C*);

    bool hasMountInStandBox() const {
        return static_cast<int32_t>(descriptors_->mountdisplayid) > 0 && mount_display_id_ != 0;
    }

    bool isFriendly(CGUnit_C* player = object_mgr::get<CGUnit_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer)) const {
        if (!player) { return false; }
        UnitReaction reaction = player->getUnitReaction(const_cast<CGUnit_C*>(this));
        return (reaction >= eReactionFriendly) ||
            (reaction == eReactionNeutral && !player->canAttackAny(const_cast<CGUnit_C*>(this)));
    }

    float getInteractDistanceSq() const {
        float reach = descriptors_->combatreach;
        float val = reach + friendly_reach_added_dist;  // 4.0f
        return val * val;
    }

    bool isLootable() const { return (getValue<uint32_t>(eUnitDynamicFlags) & eUnitDynflagLootable) != 0; }

    bool isOnTaxi() const { return (getValue<uint32_t>(eUnitFieldFlags) & eUnitFlagOnTaxi) != 0; }

    bool isNamedUnit() {
        const char* name = this->getName(nullptr, 1);
        if (name == nullptr) { return false; }
        const char* unknown_text = framescript::getText{}("UNKNOWNOBJECT", -1, 0);
        return (unknown_text == nullptr || *unknown_text == '\0' || std::strcmp(name, unknown_text) != 0) &&
            std::strcmp(name, "Unknown Being") != 0;
    }

    bool namePointFinal() {
        CM2Model* name_model = this->world_model_;
        return name_model != nullptr && this->isReadyToDraw() && name_model->isLoaded(0, 0) != 0 &&
            this->nameChainPlaced();
    }

    bool readyForPlate() {
        if (!this->isNamedUnit()) { return false; }
        if (this->namePointFinal()) { return true; }
        const CM2Model* name_model = this->world_model_;
        if (name_model == nullptr) { return true; }
        constexpr uint32_t kNamePointWaitMs = 1000;
        const uint32_t born = std::max(name_model->init_time_, name_model->chainRoot()->init_time_);
        return name_model->scene_->time_ - born >= kNamePointWaitMs;
    }

    // same test as the engine's skin cursor
    bool canSkin() const {
        return (getValue<uint32_t>(eUnitFieldFlags) & eUnitFlagSkinnable) != 0 &&
            CGSpellBook::getSkinningSpell{}(const_cast<CGUnit_C*>(this)) != 0;
    }

    bool skinningSkillMet() const {
        SpellRec spell;
        if (!SpellRec::getRecord(CGSpellBook::getSkinningSpell{}(const_cast<CGUnit_C*>(this)), &spell)) {
            return false;
        }
        int32_t min_points = 0;
        for (uint32_t i = 0; i < std::size(spell.effect); ++i) {
            if (spell.effect[i] == SpellRec::eEffectSkinning) {
                int32_t max_points = 0;
                SpellRec::getMinMaxPoints{}(&spell, i, &min_points, &max_points, 0, 0, 0, 0);
                break;
            }
        }
        const auto level = getValue<int32_t>(eUnitFieldLevel);
        const int32_t required = level <= 10 ? 1 : level < 20 ? (level * 5 - 50) * 2 : level * 5;
        return min_points >= required;
    }

    bool canRemoveInsignia(CGUnit_C* player) {
        return getValue<int32_t>(eUnitFieldHealth) <= 0 &&
            (getValue<uint32_t>(eUnitDynamicFlags) & eUnitDynflagDead) == 0 && canSkin() && !player->canAssist(this, 0);
    }

    bool nameChainPlaced() const {
        if (world_model_ == nullptr) { return false; }
        const CM2Model* root = world_model_->chainRoot();
        if ((root->flags10_ & CM2Model::eWorldTransformSet) == 0) { return false; }
        const Mat4f& w = root->world_transform_;
        return w[3][0] != 0.0f || w[3][1] != 0.0f || w[3][2] != 0.0f;
    }

    // 0x0072B2F5
    bool inPlateRange(float max_distance_sq = game_ui::nameplate_max_distance_sq) {
        const CGCamera* camera = CGCamera::get{}();
        auto* target = camera != nullptr ? object_mgr::get<CGUnit_C>(camera->target_guid_, eTypemaskUnit) : nullptr;
        if (target == nullptr || target == this) { return false; }
        Vec3f from;
        Vec3f to;
        target->getPosition(from);
        this->getPosition(to);
        const Vec3f d = to - from;
        const auto sq = [](float v) { return static_cast<double>(v) * v; };
        if (sq(d.y) + sq(d.x) + sq(d.z) <= max_distance_sq) { return true; }
        const auto* map = client_db::getRowById<MapRec>("map", game_ui::current_map_id);
        return map != nullptr && map->instance_type == MapRec::kInstanceArena;
    }

    bool plateKindShown() {
        if (this->getValue<int32_t>(eUnitFieldHealth) <= 0 ||
            (this->getValue<uint32_t>(eUnitFieldFlags) & eUnitFlagUninteractible) != 0) {
            return false;
        }
        auto* player = object_mgr::get<CGUnit_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
        if (player == nullptr) { return false; }
        const bool friendly =
            (this->entry_->type & eTypemaskPlayer) != 0 ? player->isSameSideFriend(this) : !player->canAttackAny(this);
        return (friendly ? game_ui::nameplate_show_friends : game_ui::nameplate_show_enemies)->int_value_ != 0;
    }

    // retail's nameplateOtherAtBase gate
    bool canPutPlateAtBase() {
        auto* player = object_mgr::get<CGUnit_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
        return player == nullptr || this->getUnitReaction(player) <= eReactionHostile;
    }

    // retail's nameplate base point
    Vec3f plateBasePosition(CSimpleCamera* camera, float selection_radius) {
        Vec3f pos;
        this->getPosition(pos);
        Vec3f forward;
        camera->getForwardVector(&forward);
        float fx = forward.x;
        float fy = forward.y;
        const float length_sq = fx * fx + fy * fy;
        if (length_sq > 2.3841858e-7f) {
            const float inv = 1.0f / std::sqrt(length_sq);
            fx *= inv;
            fy *= inv;
        }
        const float half = (selection_radius >= 0.0f ? std::min(selection_radius, 100.0f) : 0.0f) * 0.5f;
        pos.x -= half * fx;
        pos.y -= half * fy;
        return pos;
    }

    bool castBitSkipped() const {
        const guid_t guid = this->getGuid();
        return guid != object_mgr::getTargetGuid() && guid != object_mgr::getFocusGuid() &&
            guid != object_mgr::getPlayerGuid();
    }

    void processSkippedCastBit(int spell_id) {
        if (!this->castBitSkipped()) { return; }
        SpellRec spell;
        if (SpellRec::getRecord(static_cast<uint32_t>(spell_id), &spell)) {
            static_cast<void>(this->processCastNotInterruptible(&spell));
        }
    }

    bool recheckSkippedCastBit() {
        if ((this->cast_spell_id_ == 0 && this->channel_spell_id_ == 0) || !this->castBitSkipped()) { return false; }
        SpellRec spell;
        if (!SpellRec::getRecord(this->cast_spell_id_, &spell) &&
            !SpellRec::getRecord(this->channel_spell_id_, &spell)) {
            return false;
        }
        if (spell.prevention_type != SpellRec::ePreventionSilence) { return false; }
        const bool before = this->isCastNotInterruptible();
        static_cast<void>(this->processCastNotInterruptible(&spell));
        return this->isCastNotInterruptible() != before;
    }

	void dropPlayerCastImmunities() {
		if (this->type_id_ != eTypeidPlayer || this->getGuid() == object_mgr::getPlayerGuid()) { return; }
		this->cast_school_immunities_ = 0;
		this->cast_mechanic_immunities_ = 0;
	}

    float distanceToSq(CGUnit_C* other) {
        Vec3f this_pos{};
        Vec3f other_pos{};
        this->getPosition(this_pos);
        other->getPosition(other_pos);
        return (other_pos - this_pos).lengthSq();
    }

    CGChatBubbleFrame* attachChatBubble(CSimpleFrame* wf, const char* text, const ColorBGRA<>& color) {
        this->chatBubbleRemove();
        CGChatBubbleFrame* bubble = CGChatBubbleFrame::getNew{}(wf);
        this->chat_bubble_ = bubble;
        const guid_t guid = this->getGuid();
        bubble->initialize(&guid, text, &color);
        return bubble;
    }

    bool inChatBubbleShowRange(CGUnit_C* other) {
        return this->distanceToSq(other) <= CGChatBubbleFrame::engine_range_sq;
    }

    bool inChatBubbleView(CGUnit_C* other) {
        if (this->world_obj_ == nullptr || CMapEntity::isDrawn{}(this->world_obj_) == 0) { return false; }
        return this->distanceToSq(other) < CGChatBubbleFrame::engine_range_sq;
    }

    void showChatBubble(CSimpleFrame* parent, CGUnit_C* player, const char* text, const ColorBGRA<>& color,
        uint32_t received, int32_t extra_duration) {
        CGChatBubbleFrame* bubble = this->attachChatBubble(parent, text, color);
        bubble->show_time_ = received;
        bubble->duration_ += extra_duration;
        if (!this->inChatBubbleView(player)) { bubble->hold(); }
    }

    // retail UpdateObjectSelectionRadius's box radius; camera_action_cam::selectionRadius (CameraActionCamTarget.h) is
    // a copy for the engine-free camera_lab, keep the two in sync
    static float selectionRadius(float extent_x, float extent_y, float true_scale) {
        if (!(std::fabs(extent_x) >= kNonZero) && !(std::fabs(extent_y) >= kNonZero)) { return 1.2f; }
        const float scaled = (true_scale * std::sqrt(extent_x * extent_x + extent_y * extent_y)) * 0.5f;
        float radius = std::sqrt(scaled);
        if (scaled > 1.2f) { radius += std::sqrt(scaled - 1.2f) * (scaled - 1.2f) * 0.15f; }
        return radius;
    }

    // retail's selection radius
    float selectionRadius() {
        AaBox box;
        this->getStandBox(&box);
        const Vec3f size = box.size();
        return selectionRadius(size.x, size.y, this->getTrueScale());
    }
};

static_assert(offsetof(CGUnit_C, cast_school_immunities_) == 0xA64);
static_assert(offsetof(CGUnit_C, cast_mechanic_immunities_) == 0xA68);
static_assert(offsetof(CGUnit_C, smooth_facing_) == 0xAA0);
