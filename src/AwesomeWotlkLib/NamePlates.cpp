#include "NamePlates.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "Extensions.h"
#include "NamePlateManager.h"
#include "NamePlateSettings.h"
#include "WorldCull.h"

#include "include/Camera/CGCamera.h"
#include "include/FrameScript/FrameScript.h"
#include "include/Game/CGGameUI.h"
#include "include/Game/CGInputControl.h"
#include "include/Lib/Lua.h"
#include "include/Math/Math.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/ObjectManager/ObjectManager.h"
#include "include/UI/CGNamePlateFrame.h"
#include "include/UI/CLayoutFrame.h"
#include "include/UI/UIBindings.h"
#include "include/World/CGWorldFrame.h"
#include "include/World/FrameTime.h"

using namespace name_plates;

namespace {
using extensions::console::kEventRegistry;

// whether an off-screen plate of this unit is kept alive and clamped
template <ClampMode Clamp>
bool clampsUnit(CGUnit_C* unit) {
    if constexpr (Clamp == ClampMode::eDisabled) {
        return false;
    } else {
        const Settings& s = *kSettings;
        return s.clampFilterPasses(unit->getGuid(), object_mgr::getTargetGuid(), game_ui::inCombatLockdown()) &&
            (!Settings::isBossMode(Clamp) || unit->getCreatureRank() == eRankWorldboss) &&
            s.clampsAffiliation([unit] { return unit->isFriendly(); });
    }
}

bool clampsUnit(CGUnit_C* unit) {
    switch (kSettings->clampMode()) {
        case ClampMode::eAll:
            return clampsUnit<ClampMode::eAll>(unit);
        case ClampMode::eBoss:
            return clampsUnit<ClampMode::eBoss>(unit);
        case ClampMode::eAllEdges:
            return clampsUnit<ClampMode::eAllEdges>(unit);
        case ClampMode::eBossEdges:
            return clampsUnit<ClampMode::eBossEdges>(unit);
        case ClampMode::eDisabled:
        default:
            return false;
    }
}

bool plateInRange(CGUnit_C* unit) {
    return unit->inPlateRange(kSettings->plateRangeSq(unit->getGuid(), object_mgr::getTargetGuid()));
}

HOOKKIT_NAMED_BIND_RAW(plateRange_site, 0x0072B2DB, {"shown", 0x0072B342}, {"hidden", 0x0072B247}) {
    const uintptr_t in_range = HOOKKIT_LAMBDA_ADDR([](CGUnit_C* unit) { return plateInRange(unit); });
    constexpr uintptr_t kShown = plateRange_site::target("shown");
    constexpr uintptr_t kHidden = plateRange_site::target("hidden");
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(pushReg(Reg::eSi))  // unit
        .build(in_range, branchOnResult(ResultWidth::eByte, jmpTo(kShown), jmpTo(kHidden)));
};

// full replacement
HOOKKIT_CALLSITE_HOOK(updateNamePlatePositions_call, 0x004F90DD, CGWorldFrame::updateNamePlatePositions, 10, 8);
HOOKKIT_BIND(updateNamePlatePositions_call, [](CGWorldFrame* self) { kPlates->update(self); });

HOOKKIT_BIND(CGUnit_C::updateReaction_hook, [](CGUnit_C* self, char update_all) {
    const int result = self->updateReaction(update_all);
    kPlates->onReactionChanged(self);
    return result;
});

// full replacement; the engine's own caller cleans the stack, see the nop in initialize
template <bool AtBase, ClampMode Clamp>
bool plateVisible(CGUnit_C* self, CGWorldFrame* wf, Vec3f* out) {
    if (self->nameplate_ == nullptr && !self->readyForPlate()) { return false; }

    const Settings& s = *kSettings;
    Vec3f world_pos;
    if (self->nameChainPlaced()) {
        if (AtBase && self->canPutPlateAtBase()) {
            // no placement: the plate's top goes on the point, where retail puts its bottom
            world_pos = self->plateBasePosition(wf->camera_, self->selectionRadius());
        } else {
            self->getNamePosition(world_pos);
            world_pos.z += s.placement;
        }
    } else {
        // original fallback without a model: 1.25 heights above the position
        self->getPosition(world_pos);
        world_pos.z += self->height_ * self->scale_ * 1.25f;
        world_pos.z += s.placement;
    }
    const auto [mask, behind, depth] = wf->projectName(world_pos, *out);
    if (!behind && mask == 15) { return true; }
    if (!behind && mask > 0) {
        const auto within = [wf, out](Vec2f ndc_margin) {
            const Vec2f margin = math::ndcToDdc(ndc_margin);
            return (out->x >= -margin.x) && (out->x <= (wf->rect_.right - wf->rect_.left) + margin.x) &&
                (out->y >= -margin.y) && (out->y <= (wf->rect_.top - wf->rect_.bottom) + margin.y);
        };
        constexpr Vec2f kHalfPlate{CGNamePlateFrame::kDefaultWidth * 0.5f, CGNamePlateFrame::kDefaultHeight * 0.5f};
        // >=50% out of the viewport but still visible, or near enough that the static name would still reach in: keep
        // it, prevents static names popping in
        if (within(kHalfPlate) || within(wf->nameHalfExtent(self, depth, s.placement))) { return true; }
    }
    if (!clampsUnit<Clamp>(self)) { return false; }
    if constexpr (Settings::isEdgeMode(Clamp)) {
        return mask > 0;
    } else {
        return mask == 7;
    }
}

constexpr ClickLogic clickLogic(MouseMode mode) {
    if (hasFlag(mode, MouseMode::eClickThruEnemy)) { return ClickLogic::eThruEnemy; }
    if (hasFlag(mode, MouseMode::eClickThruFriend)) { return ClickLogic::eThruFriend; }
    return ClickLogic::eNone;
}

// full replacement
template <FreezeMode Mode, FreezeAffiliation Affiliation, ClickLogic Click>
void pickFocus(Vec3f* pos) {
    const CGInputControl* input = CGInputControl::get{}();
    if (input == nullptr) { return; }

    // the engine holds focus still under a mouse button, the pre-press pick stays the plate pressed on
    CGNamePlateFrame*& focus = CGNamePlateFrame::focus;
    if ((input->control_flags_ & CGInputControl::kMouseBusyFlags) == 0) {
        CGNamePlateFrame* prio = kPlates->pickPlate<Click>(pos);
        if (prio != focus) {
            if (focus != nullptr) { focus->onFocusLost(); }
            focus = prio;
            if (prio != nullptr) { prio->onFocusGained(); }
            markDirty();
        }
    }
    if constexpr (Mode != FreezeMode::eDisabled) {
        if constexpr (freezesInCombatOnly(Mode)) {
            if (!game_ui::inCombatLockdown()) { return; }
        }
        kPlates->setHover<freezesTarget(Mode), Affiliation>(focus, pos);
    }
}

// focus updates stop while a mouse button is held, a camera drag would keep the highlight
HOOKKIT_BIND(CGInputControl::handleMouseMoveRelative_hook, [](CGInputControl* self, void* event) {
    self->handleMouseMoveRelative(event);
    if (!self->isDragging(CGInputControl::input_event_time)) { return; }
    if (CGNamePlateFrame*& focus = CGNamePlateFrame::focus; focus != nullptr) {
        focus->onFocusLost();
        focus = nullptr;
        markDirty();
    }
});

// fires on combat mode changes; forces a pass even when everything is perfectly stationary
HOOKKIT_BIND(CGUIBindings::setBindingModeState_hook, [](CGUIBindings* self, int mode_index, int enabled) {
    markDirty();
    self->setBindingModeState(mode_index, enabled);
});

// full replacement
HOOKKIT_BIND(CGUnit_C::updateSpellCastBars_hook, [](CGUnit_C* self, uint32_t time) {
    if (CGNamePlateFrame* plate = self->nameplate_) { plate->updateCastBar(self, time); }
});

HOOKKIT_BIND(CGUnit_C::stopNamePlateSpellbar_hook, [](CGUnit_C*) {});

template <bool CastBars>
void onTarget(guid_t guid) {
    game_ui::target{}(guid);
    if constexpr (CastBars) {
        if (auto* unit = object_mgr::get<CGUnit_C>(object_mgr::getTargetGuid(), eTypemaskUnit)) {
            CGUnit_C::updateSpellCastBars_hook::viaDetour(unit, frame_time::cur_time_ms);
        }
    }
    markDirty();
}

void applyCastBars(int enabled, bool changed) {
    if (!changed) { return; }
    const bool on = enabled != 0;
    static_cast<void>(hookkit::HookTransaction::reinstallIf(CGUnit_C::updateSpellCastBars_hook{}, on));
    static_cast<void>(hookkit::HookTransaction::reinstallIf(CGUnit_C::stopNamePlateSpellbar_hook{}, on));
    using TargetHook = game_ui::target_hook;
    static_cast<void>(hookkit::HookTransaction::reinstall(
        TargetHook{}, on ? TargetHook::staticDetour<onTarget<true>>() : TargetHook::staticDetour<onTarget<false>>()));
    if (!game_ui::isInWorld()) { return; }
    const guid_t target = object_mgr::getTargetGuid();
    for (const Entry* e : kPlates->get()) {
        CGUnit_C* unit = e->ptr != nullptr ? e->ptr->boundUnit() : nullptr;
        if (unit == nullptr) { continue; }
        if (!on && unit->getGuid() != target) { unit->stopNamePlateSpellbar(); }
        CGUnit_C::updateSpellCastBars_hook::viaDetour(unit, frame_time::cur_time_ms);
    }
}

HOOKKIT_BIND(game_ui::clearTarget_hook, [](guid_t guid, int flag) {
    game_ui::clearTarget{}(guid, flag);
    markDirty();
});

// the constructor leaves the bytes the ext state lives in untouched, reused blocks would keep stale ids
HOOKKIT_BIND(CGNamePlateFrame::ctor_hook, [](CGNamePlateFrame* self, CSimpleFrame* parent) {
    CGNamePlateFrame* result = self->ctor(parent);
    CGNamePlateFrameExt::of(result)->reset();
    return result;
});

HOOKKIT_BIND(CGNamePlateFrame::init_hook, [](CGNamePlateFrame* self, CGUnit_C* unit) {
    self->onFocusLost();
    self->init(unit);
    kPlates->onBound(CGNamePlateFrameExt::of(self));
});

HOOKKIT_BIND(CGNamePlateFrame::wipeActive_hook, [] {
    kPlates->clearAll();
    return CGNamePlateFrame::wipeActive{}();
});

HOOKKIT_BIND(CGNamePlateFrame::wipeCDA_hook, [] {
    kPlates->clearAll();
    return CGNamePlateFrame::wipeCDA{}();
});

// skips the engine's own frame level assignment, levels are set in updateNamePlatePositions
HOOKKIT_NAMED_BIND_RAW(plateLevel_site, 0x0098E9F9, 0x0098EA27) {
    constexpr uintptr_t kJmpback = plateLevel_site::target();
    return CallsiteTrampolineBuilder{}.assertOnBuildFailure().build(jmpTo(kJmpback, pushReg(Reg::eDi)));
};

HOOKKIT_NAMED_BIND_RAW(plateAlpha_site, 0x0098EAA7, 0x0098EAD2) {
    const uintptr_t alpha = HOOKKIT_LAMBDA_ADDR([](CGUnit_C* unit) -> uint8_t {
        if (unit == nullptr || unit->nameplate_ == nullptr) { return 255; }
        const Settings& s = *kSettings;
        const Derived& d = derived_settings;
        CGNamePlateFrameExt* plate = CGNamePlateFrameExt::of(unit->nameplate_);

        const guid_t target_guid = object_mgr::getTargetGuid();
        const bool is_target_or_mouse_over =
            target_guid != 0 ? unit->getGuid() == target_guid : plate == CGNamePlateFrame::focus;
        uint8_t target_alpha = 255;
        if (target_guid != 0 && !is_target_or_mouse_over) { target_alpha = d.non_target_alpha; }

        if (!is_target_or_mouse_over && d.occlusion_on &&
            (static_cast<OcclusionMode>(s.occlusion_mode) == OcclusionMode::eAlways || !game_ui::inCombatLockdown()) &&
            !plate->isOpaque()) {
            if (CGCamera* camera = CGCamera::get{}()) {
                Vec3f hit_point;
                float dist = 1.0f;
                Vec3f start = camera->pos_;
                Vec3f end;
                unit->getPosition(end);
                end.z += unit->movement_.bounding_height_ * 0.666f;

                if (math::trace(start, end, CGWorldFrame::kWorldTraceHitFlags, hit_point, dist)) {
                    if (d.occlude_up) {
                        target_alpha = std::min(target_alpha, d.occlusion_cap);
                    } else {
                        target_alpha = static_cast<uint8_t>(static_cast<float>(target_alpha) * d.occlusion_scale);
                    }
                }
            }
        }

        if (plate->isFresh()) {
            plate->setFresh(false);
            return target_alpha;
        }

        const auto current = static_cast<float>(plate->alpha_self_);
        const float delta = static_cast<float>(target_alpha) - current;
        if (std::abs(delta) < 0.5f) { return target_alpha; }

        const CGWorldFrame* wf = CGWorldFrame::get();
        const float step = delta * perFrame(s.alpha_speed, wf != nullptr ? sceneDelta(wf) : 1.0f / kTunedFps);
        const float next_alpha = current + (std::abs(step) < 1.0f ? std::copysign(1.0f, delta) : step);

        if (std::abs(static_cast<float>(target_alpha) - next_alpha) < 1.0f) { return target_alpha; }
        const bool overshoot =
            (delta > 0.0f && next_alpha > target_alpha) || (delta < 0.0f && next_alpha < target_alpha);
        return overshoot ? target_alpha : static_cast<uint8_t>(next_alpha);
    });
    constexpr uintptr_t kJmpback = plateAlpha_site::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(pushReg(Reg::eDi))
        .build(alpha, jmpTo(kJmpback, pushReg(Reg::eAx)));
};
}  // namespace

namespace {
namespace views = world_cull::views;

HOOKKIT_CALLSITE_HOOK(plateGateFirst_call, 0x0072B094, CMapEntity::isDrawn);
HOOKKIT_CALLSITE_HOOK(plateGateSecond_call, 0x0072B2B5, CMapEntity::isDrawn);
HOOKKIT_CALLSITE_HOOK(plateGateUpdate_call, 0x00734504, CMapEntity::isDrawn);

bool wantsClampView(CMapEntity* entity) {
    if (entity->owner_guid_ == 0 || CMapEntity::isDrawn{}(entity) != 0) { return false; }
    auto* unit = object_mgr::get<CGUnit_C>(entity->owner_guid_, eTypemaskUnit);
    return unit != nullptr && plateInRange(unit) && clampsUnit(unit) && unit->plateKindShown();
}

constexpr views::Spec clampView(views::Side side, const Rectf& rect) {
    return {.side = side, .rect = rect, .screen = true, .wants = wantsClampView, .animates = true};
}

constexpr auto kClampViews = std::to_array<views::Spec>({
    clampView(views::Side::eUp, {-1.0f, -1.0f, 0.0f, 1.0f}),
    clampView(views::Side::eLeft, {-1.0f, 0.0f, 1.0f, 1.0f}),
    clampView(views::Side::eRight, {-1.0f, -1.0f, 1.0f, 0.0f}),
});

constexpr utils::Accessor<std::vector<views::Id>, struct OpenClampViewsTag> kOpenClampViews;

int plateDrawn(CMapEntity* entity) {
    if (CMapEntity::isDrawn{}(entity) != 0) { return 1; }
    return std::ranges::any_of(*kOpenClampViews, [entity](views::Id id) { return views::reached(id, entity); }) ? 1 : 0;
}

using VisibleHook = CGUnit_C::isVisible_hook;

template <bool AtBase>
void* visibleDetour(ClampMode clamp) {
    switch (clamp) {
        case ClampMode::eAll:
            return VisibleHook::staticDetour<plateVisible<AtBase, ClampMode::eAll>>();
        case ClampMode::eBoss:
            return VisibleHook::staticDetour<plateVisible<AtBase, ClampMode::eBoss>>();
        case ClampMode::eAllEdges:
            return VisibleHook::staticDetour<plateVisible<AtBase, ClampMode::eAllEdges>>();
        case ClampMode::eBossEdges:
            return VisibleHook::staticDetour<plateVisible<AtBase, ClampMode::eBossEdges>>();
        case ClampMode::eDisabled:
        default:
            return VisibleHook::staticDetour<plateVisible<AtBase, ClampMode::eDisabled>>();
    }
}

void applyVisible() {
    const Settings& s = *kSettings;
    void* detour = s.other_at_base != 0 ? visibleDetour<true>(s.clampMode()) : visibleDetour<false>(s.clampMode());
    static_cast<void>(hookkit::HookTransaction::reinstall(VisibleHook{}, detour));
    markDirty();
}

void applyClampMode(int, bool changed) {
    if (!changed) { return; }
    const Settings& s = *kSettings;
    const ClampViews clamp_views = s.clampViews();
    size_t wanted = 0;
    if (s.clampMode() != ClampMode::eDisabled && clamp_views != ClampViews::eDisabled) {
        wanted = clamp_views == ClampViews::eTopSides && s.clampAllEdges() ? kClampViews.size() : 1;
    }
    auto& ids = *kOpenClampViews;
    while (ids.size() > wanted) {
        views::close(ids.back());
        ids.pop_back();
    }
    while (ids.size() < wanted) {
        ids.push_back(views::open(kClampViews[ids.size()]));
    }
    const bool on = wanted != 0;
    static_cast<void>(hookkit::HookTransaction::reinstallIf<plateDrawn>(plateGateFirst_call{}, on));
    static_cast<void>(hookkit::HookTransaction::reinstallIf<plateDrawn>(plateGateSecond_call{}, on));
    static_cast<void>(hookkit::HookTransaction::reinstallIf<plateDrawn>(plateGateUpdate_call{}, on));
    applyVisible();
    kPlates->refreshClamping();
}

void applyStackingMode(int, bool changed) {
    if (!changed) { return; }
    kPlates->refreshStacking();
    markDirty();
}

void applyDerived() {
    derived_settings = Derived::make(*kSettings);
    markDirty();
}

using FocusHook = CGUnit_C::setNamePlateFocus_hook;

template <FreezeMode Mode, ClickLogic Click>
void* focusDetour(FreezeAffiliation affiliation) {
    if constexpr (Mode == FreezeMode::eDisabled) {
        return FocusHook::staticDetour<pickFocus<Mode, FreezeAffiliation::eAll, Click>>();
    } else {
        switch (affiliation) {
            case FreezeAffiliation::eEnemy:
                return FocusHook::staticDetour<pickFocus<Mode, FreezeAffiliation::eEnemy, Click>>();
            case FreezeAffiliation::eFriendly:
                return FocusHook::staticDetour<pickFocus<Mode, FreezeAffiliation::eFriendly, Click>>();
            case FreezeAffiliation::eAll:
            default:
                return FocusHook::staticDetour<pickFocus<Mode, FreezeAffiliation::eAll, Click>>();
        }
    }
}

template <ClickLogic Click>
void* focusDetour(FreezeMode mode, FreezeAffiliation affiliation) {
    switch (mode) {
        case FreezeMode::eAlways:
            return focusDetour<FreezeMode::eAlways, Click>(affiliation);
        case FreezeMode::eCombat:
            return focusDetour<FreezeMode::eCombat, Click>(affiliation);
        case FreezeMode::eAlwaysNoTarget:
            return focusDetour<FreezeMode::eAlwaysNoTarget, Click>(affiliation);
        case FreezeMode::eCombatNoTarget:
            return focusDetour<FreezeMode::eCombatNoTarget, Click>(affiliation);
        case FreezeMode::eDisabled:
        default:
            return focusDetour<FreezeMode::eDisabled, Click>(affiliation);
    }
}

void applyFocus() {
    const Settings& s = *kSettings;
    const auto mode = static_cast<FreezeMode>(s.freeze_mode);
    const auto affiliation = static_cast<FreezeAffiliation>(s.freeze_affiliation);
    void* detour;
    switch (clickLogic(derived_settings.mouse_mode)) {
        case ClickLogic::eThruEnemy:
            detour = focusDetour<ClickLogic::eThruEnemy>(mode, affiliation);
            break;
        case ClickLogic::eThruFriend:
            detour = focusDetour<ClickLogic::eThruFriend>(mode, affiliation);
            break;
        case ClickLogic::eNone:
        default:
            detour = focusDetour<ClickLogic::eNone>(mode, affiliation);
            break;
    }
    static_cast<void>(hookkit::HookTransaction::reinstall(FocusHook{}, detour));
    markDirty();
}

void applyMouseMode() {
    applyDerived();
    applyFocus();
}

void applyDistance(float distance, bool changed) {
    if (!changed) { return; }
    game_ui::nameplate_max_distance_sq = distance * distance;
    markDirty();
}

// numeric guid string at arg 1, 0 if missing
guid_t guidArg(LuaState* l) {
    const char* guid_str = lua::checkString(l, 1);
    return guid_str != nullptr ? std::strtoull(guid_str, nullptr, 0) : 0;
}

int pushPlate(LuaState* l, guid_t guid) {
    CGNamePlateFrame* plate = kPlates->getPlate(guid);
    if (plate == nullptr) { return 0; }
    lua::pushframe(l, plate);
    return 1;
}

int luaGetNamePlates(LuaState* l) {
    lua::createTable(l, 0, 0);
    int id = 1;
    for (const Entry* e : kPlates->get()) {
        lua::pushframe(l, e->ptr);
        lua::rawSetI(l, -2, id++);
    }
    return 1;
}

int luaGetNamePlateForUnit(LuaState* l) {
    const char* token = lua::checkString(l, 1);
    return token != nullptr ? pushPlate(l, object_mgr::string2Guid(token)) : 0;
}

int luaGetNamePlateByGuid(LuaState* l) { return pushPlate(l, guidArg(l)); }

int luaGetNamePlateTokenByGuid(LuaState* l) {
    const guid_t guid = guidArg(l);
    if (guid == 0) { return 0; }
    lua::pushString(l, kPlates->getToken(guid));
    return 1;
}

int luaOpenNamePlates(LuaState* l) {
    static constexpr std::array<lua::LuaLReg, 4> kFuncs = {{
        {.name = "GetNamePlates", .func = luaGetNamePlates},
        {.name = "GetNamePlateForUnit", .func = luaGetNamePlateForUnit},
        {.name = "GetNamePlateByGUID", .func = luaGetNamePlateByGuid},
        {.name = "GetNamePlateTokenByGUID", .func = luaGetNamePlateTokenByGuid},
    }};
    lua::createTable(l, 0, kFuncs.size());
    for (const auto& [name, func] : kFuncs) {
        lua::pushCFunction(l, func);
        lua::setField(l, -2, name);
    }
    lua::setGlobal(l, "C_NamePlate");
    return 0;
}
}  // namespace

guid_t name_plates::getTokenGuid(int id) { return kPlates->getTokenGuid(id); }

int name_plates::getTokenId(guid_t guid) { return kPlates->getTokenId(guid); }

void name_plates::initialize(hookkit::HookTransaction& tx) {
    auto& cvars = *extensions::console::kCvarRegistry;

    kPlates->init(kMaxPlates);

    extensions::console::kLuaLibRegistry->add(luaOpenNamePlates);
    kEventRegistry->add(kEventCreated);
    kEventRegistry->add(kEventUnitAdded);
    kEventRegistry->add(kEventUnitRemoved);

    constexpr auto kHitboxTop = static_cast<int>(CLayoutFrame::eHbTop);
    constexpr auto kHitboxBottom = static_cast<int>(CLayoutFrame::eHbBottom);
    constexpr auto kStackingMax = static_cast<int>(StackingMode::eFriendly);
    constexpr auto kClampMax = static_cast<int>(ClampMode::eBossEdges);
    constexpr auto kClampFilterMax = static_cast<int>(ClampFilter::eTargetCombat);
    constexpr auto kClampAffiliationMax = static_cast<int>(ClampAffiliation::eFriendly);
    constexpr auto kClampViewsMax = static_cast<int>(ClampViews::eTopSides);
    constexpr auto kFreezeMax = static_cast<int>(FreezeMode::eCombatNoTarget);
    constexpr auto kFreezeAffiliationMax = static_cast<int>(FreezeAffiliation::eFriendly);
    constexpr auto kMouseModeMax = static_cast<int>(kMouseModeMap.size()) - 1;

    cvars.add<float>({
        .name = "nameplateDistance",
        .init = 41.0f,
        .min{41.0f},
        .max{200.0f},
        .on_change = applyDistance
    });
    cvars.add<float>({
        .name = "nameplateTargetDistance",
        .init = -1.0f,
        .min{-1.0f},
        .max{200.0f},
        .on_change = markDirty
    });
    cvars.add<float>({
        .name = "nameplatePlacement",
        .init = 2.0f / 3.0f,
        .min{-1.0f},
        .max{10.0f},
        .fmt = "%.4f",
        .on_change = markDirty
    });
    cvars.add<int>({
        .name = "nameplateOtherAtBase",
        .desc = "Position other nameplates at the base, rather than overhead",
        .init = 0,
        .min{0},
        .max{1},
        .on_change = applyVisible
    });
    cvars.add<int>({
        .name = "nameplateMouseMode",
        .init = 0,
        .min{0},
        .max{kMouseModeMax},
        .on_change = applyMouseMode
    });
    cvars.add<float>({.name = "nameplateBandX", .init = 0.7f, .min{0.1f}, .max{1.0f}, .on_change = markDirty});
    cvars.add<float>({.name = "nameplateBandY", .init = 1.0f, .min{0.1f}, .max{1.5f}, .on_change = markDirty});
    cvars.add<int>({
        .name = "nameplateHitboxAnchor",
        .init = 1,
        .min{kHitboxTop},
        .max{kHitboxBottom},
        .on_change = markDirty
    });
    cvars.add<float>({.name = "nameplateHitboxWidthE", .init = 1.0f, .min{0.0f}, .max{1.0f}, .on_change = markDirty});
    cvars.add<float>({.name = "nameplateHitboxHeightE", .init = 1.0f, .min{0.0f}, .max{1.0f}, .on_change = markDirty});
    cvars.add<float>({.name = "nameplateHitboxWidthF", .init = 1.0f, .min{0.0f}, .max{1.0f}, .on_change = markDirty});
    cvars.add<float>({.name = "nameplateHitboxHeightF", .init = 1.0f, .min{0.0f}, .max{1.0f}, .on_change = markDirty});
    cvars.add<float>({
        .name = "nameplateRaiseSpeed",
        .init = 100.0f,
        .min{1.0f},
        .max{250.0f},
        .on_change = applyDerived
    });
    cvars.add<float>({
        .name = "nameplateLowerSpeed",
        .init = 100.0f,
        .min{1.0f},
        .max{250.0f},
        .on_change = applyDerived
    });
    cvars.add<float>({
        .name = "nameplatePullSpeed",
        .init = 50.0f,
        .min{1.0f},
        .max{250.0f},
        .on_change = applyDerived
    });
    cvars.add<float>({.name = "nameplateRaiseDistance", .init = 8.0f, .min{1.0f}, .max{20.0f}, .on_change = markDirty});
    cvars.add<float>({.name = "nameplatePullDistance", .init = 0.25f, .min{0.0f}, .max{0.75f}, .on_change = markDirty});
    cvars.add<float>({
        .name = "nameplateOcclusionAlpha",
        .init = 1.0f,
        .min{-1.0f},
        .max{1.0f},
        .on_change = applyDerived
    });
    cvars.add<int>({.name = "nameplateOcclusionMode", .init = 0, .min{0}, .max{1}, .on_change = markDirty});
    cvars.add<float>({
        .name = "nameplateNonTargetAlpha",
        .init = 0.5f,
        .min{0.0f},
        .max{1.0f},
        .on_change = applyDerived
    });
    cvars.add<float>({
        .name = "nameplateAlphaSpeed",
        .init = 0.25f,
        .min{0.01f},
        .max{1.0f},
        .fmt = "%.3f",
        .on_change = markDirty
    });
    cvars.add<float>({.name = "nameplateInertia", .init = 1.0f, .min{0.0f}, .max{20.0f}, .on_change = markDirty});
    cvars.add<float>({
        .name = "nameplateHysteresisDecay",
        .init = 1.0f,
        .min{0.25f},
        .max{30.0f},
        .on_change = markDirty
    });
    cvars.add<int>({.name = "nameplateClampMode", .init = 0, .min{0}, .max{kClampMax}, .on_change = applyClampMode});
    cvars.add<float>({
        .name = "nameplateClampModeVOffset",
        .init = 0.01f,
        .min{0.0f},
        .max{0.05f},
        .on_change = markDirty
    });
    cvars.add<float>({
        .name = "nameplateClampModeHOffset",
        .init = 0.01f,
        .min{0.0f},
        .max{0.1f},
        .on_change = markDirty
    });
    cvars.add<int>({
        .name = "nameplateClampModeFilter",
        .init = 0,
        .min{0},
        .max{kClampFilterMax},
        .on_change = markDirty
    });
    cvars.add<int>({
        .name = "nameplateClampModeAffiliation",
        .init = 0,
        .min{0},
        .max{kClampAffiliationMax},
        .on_change = applyClampMode
    });
    cvars.add<int>({
        .name = "nameplateClampViews",
        .init = 0,
        .min{0},
        .max{kClampViewsMax},
        .on_change = applyClampMode
    });
    cvars.add<int>({.name = "nameplateMouseFreeze", .init = 0, .min{0}, .max{kFreezeMax}, .on_change = applyFocus});
    cvars.add<int>({
        .name = "nameplateMouseFreezeAffiliation",
        .init = 0,
        .min{0},
        .max{kFreezeAffiliationMax},
        .on_change = applyFocus
    });
    cvars.add<float>({
        .name = "nameplateMouseFreezeGrace",
        .init = 0.15f,
        .min{0.0f},
        .max{1.0f},
        .fmt = "%.3f",
        .on_change = markDirty
    });
    cvars.add<float>({
        .name = "nameplateMouseFreezeTime",
        .init = 0.3f,
        .min{0.0f},
        .max{2.0f},
        .fmt = "%.3f",
        .on_change = markDirty
    });
    cvars.add<int>({
        .name = "nameplateStacking",
        .init = 0,
        .min{-kStackingMax},
        .max{kStackingMax},
        .on_change = applyStackingMode
    });

    cvars.add<int>({.name = "nameplateCastBars", .init = 1, .min{0}, .max{1}, .on_change = applyCastBars});

    applyDerived();

    extensions::framescript::kTokenRegistry->add("nameplate", getTokenGuid, getTokenId);

    // the replaced isVisible cleans its own args, the caller's add esp, 8 would double it
    constexpr std::array<uint8_t, 3> kNop3 = {0x90, 0x90, 0x90};
    tx.patchBytes(reinterpret_cast<void*>(0x0072B2D0), kNop3.data(), kNop3.size());
    const float* placement = &cvars.ref<float>("nameplatePlacement");
    tx.forceWrite<const float*>(0x00715737 + 2, placement);

    FocusHook::bindStatic<pickFocus<FreezeMode::eDisabled, FreezeAffiliation::eAll, ClickLogic::eNone>>();
    VisibleHook::bindStatic<plateVisible<false, ClampMode::eDisabled>>();
    game_ui::target_hook::bindStatic<onTarget<false>>();
    tx.attach(updateNamePlatePositions_call{}, CGUnit_C::isVisible_hook{}, CGUnit_C::updateReaction_hook{}, FocusHook{},
        CGInputControl::handleMouseMoveRelative_hook{}, CGUIBindings::setBindingModeState_hook{},
        game_ui::target_hook{}, game_ui::clearTarget_hook{}, CGNamePlateFrame::ctor_hook{},
        CGNamePlateFrame::init_hook{}, CGNamePlateFrame::wipeActive_hook{}, CGNamePlateFrame::wipeCDA_hook{},
        plateRange_site{}, plateLevel_site{}, plateAlpha_site{});
}
