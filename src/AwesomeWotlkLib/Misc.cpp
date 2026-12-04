#include "Misc.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cctype>
#include <cstring>
#include <charconv>
#include <cmath>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "D3D.h"
#include "Extensions.h"
#include "MiscCaptureFrame.h"
#include "MiscCaptureFrameLua.h"
#include "MiscGroundTargetClamp.h"
#include "MiscInteraction.h"
#include "MiscProjectedLayers.h"
#include "MiscPvpTargetSelection.h"
#include "Utils.h"

#include "include/DB/DBRecords.h"
#include "include/DB/ClientDB.h"
#include "include/FrameScript/FrameScript.h"
#include "include/Game/CGChat.h"
#include "include/Game/CGGameUI.h"
#include "include/Graphics/CGxDevice.h"
#include "include/Graphics/CGxDeviceD3d.h"
#include "include/Graphics/ProjectedTexture.h"
#include "include/Lib/Lua.h"
#include "include/Math/Primitives.h"
#include "include/ObjectManager/CGGameObject_C.h"
#include "include/ObjectManager/CGPlayer_C.h"
#include "include/ObjectManager/ObjectManager.h"
#include "include/ObjectManager/ObjectManagerEnums.h"
#include "include/Spell/CSpell_C.h"
#include "include/System/System.h"
#include "include/Texture/CTexture.h"
#include "include/UI/CGChatBubbleFrame.h"
#include "include/UI/UIBindings.h"
#include "include/World/CGWorldFrame.h"

namespace {
int luaQueueInteract(LuaState* l) {
    if (!game_ui::isInWorld()) { return 0; }
    if (!lua::isNoneOrNil(l, 1)) {
        const char* raw = lua::toString(l, 1);
        if (raw == nullptr) { return 0; }
        std::string mod_str = raw;

        for (char c : mod_str) {
            if (std::isalnum(static_cast<unsigned char>(c)) == 0) { return 0; }
        }
        misc_interaction::interact.queue(object_mgr::guidFromUnitId{}(mod_str.c_str()));
    } else {
        misc_interaction::interact.queueCandidate();
    }
    return 0;
}

int interactFunctionC(LuaState* l) {
    const char* param = nullptr;
    if (!lua::isNoneOrNil(l, 1)) { param = lua::toString(l, 1); }

    lua::pushCFunction(l, reinterpret_cast<lua::LuaCFunction>(framescript::secureCmdOptionsParse::kAddress));

    if (param != nullptr) {
        lua::pushString(l, param);
    } else {
        lua::pushNil(l);
    }

    if (lua::pcall(l, 1, 2, 0) != 0) {
        lua::pop(l, 1);
        lua::pushCFunction(l, luaQueueInteract);
        if (lua::isFunction(l, -1)) {
            if (lua::pcall(l, 0, 0, 0) != 0) { lua::pop(l, 1); }
        }
        return 0;
    }

    if (!lua::isNil(l, -1)) {
        lua::pushCFunction(l, luaQueueInteract);
        if (lua::isFunction(l, -1)) {
            lua::pushValue(l, -2);
            if (lua::pcall(l, 1, 0, 0) != 0) { lua::pop(l, 1); }
        }
        lua::pop(l, 3);
    } else {
        lua::pop(l, 1);
        lua::pushCFunction(l, luaQueueInteract);
        if (lua::isFunction(l, -1)) {
            if (lua::pcall(l, 0, 0, 0) != 0) { lua::pop(l, 1); }
        }
        lua::pop(l, 1);
    }
    return 0;
}
}  // namespace

namespace {
enum ObjHlMode : int {
    eHlDisabled,
    eHlAlways,
    eHlTracked,
};

enum PendingClick : int { eNone, eCursor, ePlayerLocation, eBlocked };

auto pending_click = PendingClick::eNone;

// where the last hover left the circle, in world space. Only a hover writes it: a click has to land on that circle
std::optional<Vec3f> shown_circle;

HOOKKIT_BIND(framescript::secureCmdOptionsParse_hook, [](LuaState* l) {
    int result = framescript::secureCmdOptionsParse{}(l);
    if (lua::getTop(l) < 3 || !lua::isString(l, 2) || !lua::isString(l, 3)) { return result; }

    if (!CSpell_C::isTargetingAoE{}()) { pending_click = PendingClick::eNone; }
    if (pending_click == PendingClick::eBlocked) { return result; }

    std::string_view parsed_target_view = lua::toString(l, 3);
    bool is_cursor = utils::iequals(parsed_target_view, "cursor");
    bool is_playerlocation = utils::iequals(parsed_target_view, "playerlocation");

    if (!is_cursor && !is_playerlocation) { return result; }

    pending_click = is_cursor ? PendingClick::eCursor : PendingClick::ePlayerLocation;

    std::string parsed_result = lua::toString(l, 2);
    std::string orig_string = lua::toString(l, 1);

    lua::pop(l, 3);
    lua::pushString(l, orig_string.c_str());
    lua::pushString(l, parsed_result.c_str());
    lua::pushNil(l);

    return result;
});

HOOKKIT_BIND(CGWorldFrame::onLayerTrackTerrain_hook, [](CGWorldFrame* self, CGWorldFrame::TerrainClickEvent* click) {
    if (CSpell_C::isTargetingAoE{}()) {
        if (pending_click == PendingClick::eNone) {
            pending_click = PendingClick::eBlocked;
            return self->onLayerTrackTerrain(click);
        }
        if (pending_click == PendingClick::eBlocked) { return self->onLayerTrackTerrain(click); }
    }

    auto* player = object_mgr::get<CGPlayer_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
    if (player == nullptr) { return self->onLayerTrackTerrain(click); }

    PendingClick pending = std::exchange(pending_click, PendingClick::eNone);
    if (pending == PendingClick::ePlayerLocation) {
        Vec3f player_pos{};
        player->getPosition(player_pos);
        CGWorldFrame::leftClickTerrain(0, player_pos);
    } else if (pending == PendingClick::eCursor) {
        CGWorldFrame::leftClickTerrain(click->guid, click->pos);
    }
    return self->onLayerTrackTerrain(click);
});

HOOKKIT_BIND(CSpell_C::cancelPendingAoeTargeting_hook, []() {
    pending_click = PendingClick::eNone;
    shown_circle.reset();
    return CSpell_C::cancelPendingAoeTargeting{}();
});
}  // namespace

namespace {
struct EngineWorld {
    // the cursor's own pick
    static bool pick(const Vec3f& from, const Vec3f& to, Vec3f& hit, uint64_t& object) {
        return CGWorldFrame::pickWorld(
            from, to, CGWorldFrame::kCursorTerrainFlags, CGWorldFrame::kCursorCollisionFlags, hit, object);
    }

    // only ordinary doodads go
    static bool surface(const Vec3f& from, const Vec3f& to, Vec3f& hit, uint64_t& object) {
        constexpr uint32_t kDrawn = CGWorldFrame::kCursorTerrainFlags & ~CGWorldFrame::kDoodadHitFlags;
        constexpr uint32_t kCollision = CGWorldFrame::kCursorCollisionFlags & ~CGWorldFrame::kDoodadHitFlags;
        return CGWorldFrame::pickWorld(from, to, kDrawn, kCollision, hit, object);
    }

    static bool visible(Vec3f from, Vec3f to, Vec3f& hit) {
        float dist = 0.0f;
        return math::trace(from, to, CGWorldFrame::kCursorTraceFlags, hit, dist);
    }
};

// none when no terrain spell follows this hit
std::optional<misc_ground_target_clamp::Query> clampQuery(
    CGWorldFrame* self, const CGWorldFrame::HitTestResult& hit, int kind) {
    if (kind == CGWorldFrame::eHitNothing || kind == CGWorldFrame::eHitModel || !CSpell_C::isTargetingAoE{}() ||
        !CSpell_C::canTargetTerrain{}()) {
        return std::nullopt;
    }

    const auto* cast = CSpell_C::pending_spell_cast;
    auto* unit = object_mgr::get<CGUnit_C>(cast->unit_guid, eTypemaskUnit);
    if (unit == nullptr) { return std::nullopt; }

    misc_ground_target_clamp::Query query{.ray_start = hit.ray_start, .shown = shown_circle};
    unit->getPosition(query.caster);
    self->camera_->getForwardVector(&query.camera_forward);
    CSpell_C::getSpellRange{}(unit, cast->spell_id, &query.min_range, &query.max_range, nullptr);
    return query;
}

// true when the hit moved, it then is terrain whatever it was before
bool clampTerrainHit(const misc_ground_target_clamp::Query& query, CGWorldFrame::HitTestResult& hit) {
    misc_ground_target_clamp::GroundHit ground;
    if (!misc_ground_target_clamp::clamp<EngineWorld>(query, hit.worldPos(), ground)) { return false; }

    hit.setWorldPos(ground.pos, ground.object);
    return true;
}

// only the world frame's hover
HOOKKIT_CALLSITE_HOOK(hoverHitTest_call, 0x004FA13A, CGWorldFrame::hitTestPoint_hook);

CGWorldFrame::HitTestKind clampedHoverHitTest(
    CGWorldFrame* self, float x, float y, uint32_t filter, CGWorldFrame::HitTestResult* hit) {
    const CGWorldFrame::HitTestKind kind = self->hitTestPoint(x, y, filter, hit);
    const auto query = clampQuery(self, *hit, kind);
    shown_circle.reset();
    if (!query) { return kind; }

    const bool moved = clampTerrainHit(*query, *hit);
    const Vec3f pos = hit->worldPos();
    if (moved || (pos - query->caster).lengthSq() <= query->max_range * query->max_range) { shown_circle = pos; }
    return moved ? CGWorldFrame::eHitTerrain : kind;
}

int clampedDefaultAction(CGWorldFrame* self, CGWorldFrame::ClickButton button) {
    if (button == CGWorldFrame::eClickButtonLeft) {
        const auto query = clampQuery(self, self->default_action_hit_, self->pending_action_id_);
        if (query && clampTerrainHit(*query, self->default_action_hit_)) {
            self->pending_action_id_ = CGWorldFrame::eHitTerrain;
        }
    }
    return self->performDefaultAction(button);
}

void applyGroundTargetClamp(int enabled) {
    const bool on = enabled != 0;
    static_cast<void>(hookkit::HookTransaction::reinstallIf<clampedHoverHitTest>(hoverHitTest_call{}, on));
    static_cast<void>(
        hookkit::HookTransaction::reinstallIf<clampedDefaultAction>(CGWorldFrame::performDefaultAction_hook{}, on));
}
}  // namespace

namespace {
class ReachStage final : public CGxTexExt::Source {
public:
    void bind(CGxDevice* device, const misc_projected_layers::ProjectedLayers::ReachMask& mask, const Vec3f& camera) {
        if (device->caps_.num_tmus <= kStage || !refresh(mask)) { return; }

        const Mat4f matrix = misc_projected_layers::reachMatrix(mask, camera);
        device->xformPush(eGxXformTex2, &matrix);
        bound_ = true;

        const auto set = [device](uint32_t state, void* value) {
            device->rsSet(static_cast<GxRenderState>(state + kStage), value);
        };
        set(eGxRsColorOp0, reinterpret_cast<void*>(eGxTexOpMod));
        set(eGxRsAlphaOp0, reinterpret_cast<void*>(eGxTexOpMod));
        set(eGxRsTexGen0, reinterpret_cast<void*>(eGxTexGenWorldPosition));
        set(eGxRsTexMatrixMode0, reinterpret_cast<void*>(eGxTexMatrixModeAffine));
        set(eGxRsTexture0 + 1, nullptr);
        set(eGxRsTexture0, texture_);
    }

    void unbind(CGxDevice* device) {
        if (std::exchange(bound_, false)) { device->popXform(eGxXformTex2); }
    }

    const void* pixels(int32_t, int32_t, uint32_t& pitch) override {
        pitch = misc_projected_layers::kReachTexels * sizeof(uint32_t);
        return texels_.data();
    }

private:
    static constexpr uint32_t kStage = 2;

    [[nodiscard]]
    bool refresh(const misc_projected_layers::ProjectedLayers::ReachMask& mask) {
        using namespace misc_projected_layers;
        if (texture_ == nullptr) {
            texels_.fill(kReachEmpty);
            GxTexFlags flags{};
            flags.unpacked.filter_mode = eGxTexFilterLinear;
            texture_ = CGxTexExt::create({.width = kReachTexels, .height = kReachTexels, .flags = flags}, this);
            if (texture_ == nullptr) { return false; }
            texture_->markDirty();
        }
        if (mask.covered != shown_) {
            shown_ = mask.covered;
            writeReachTexels(mask, texels_);
            constexpr int kEnd = kReachMargin + ProjectedLayers::kColumns;
            texture_->markDirty({{.x0 = kReachMargin, .y0 = kReachMargin, .x1 = kEnd, .y1 = kEnd}});
        }
        return true;
    }

    CGxTexExt* texture_ = nullptr;
    bool bound_ = false;
    decltype(misc_projected_layers::ProjectedLayers::ReachMask::covered) shown_{};
    std::array<uint32_t, misc_projected_layers::kReachTexels * misc_projected_layers::kReachTexels> texels_{};
};

constexpr utils::Accessor<ReachStage, struct ReachStageTag> kReachStage;

HOOKKIT_BIND(CGxDevice::projectTex2d_hook,
    [](AaBox* bbox, Vec4u8* color, Mat4f* matrix, float z_bias, int flags, char vtx_mode, float depth_bias) {
        AaBox new_bbox = *bbox;

        // expand Z projection range to prevent clipping on steep terrain; a blob shadow's box isn't square
        const float center_z = (new_bbox.max.z + new_bbox.min.z) * 0.5f;
        const float half = misc_projected_layers::bandHalf(
            std::max(new_bbox.max.x - new_bbox.min.x, new_bbox.max.y - new_bbox.min.y) * 0.5f,
            (new_bbox.max.z - new_bbox.min.z) * 0.5f);
        new_bbox.min.z = center_z - half;
        new_bbox.max.z = center_z + half;

        // its liquid pass has no ground bit
        const bool reticle =
            projected_texture::isAoeProj(matrix, vtx_mode) && (flags & CGWorldFrame::eHitTestGround) != 0;
        misc_projected_layers::layers.arm(new_bbox, z_bias, reticle);
        void* const result = CGxDevice::projectTex2d{}(&new_bbox, color, matrix, z_bias, flags, vtx_mode, depth_bias);
        kReachStage->unbind(CGxDevice::getDevice());
        return result;
    });

// the ramp's matrix is pushed and nothing has drawn with it yet
HOOKKIT_CALLSITE_HOOK(projectedDraw_rsPush_call, 0x007E3EB4, CGxDevice::rsPush_hook);

HOOKKIT_BIND(projectedDraw_rsPush_call, [](CGxDevice* self) {
    using misc_projected_layers::layers;
    const std::optional<misc_projected_layers::RampPlane> plane = layers.solve(projected_texture::gatheredBatches());
    if (!plane) {
        self->rsPush();
        return;
    }

    const Vec3f& camera = CGWorldFrame::get()->camera_->pos_;
    self->setXform(eGxXformTex1, misc_projected_layers::rampMatrix(*plane, camera, layers.zBias()));
    self->rsPush();
    kReachStage->bind(self, layers.reachMask(), camera);
});

void applyProjectedMode(int enabled) {
    const bool on = enabled != 0;
    if (on == CGxDevice::projectTex2d_hook::attached.load()) { return; }

    hookkit::HookTransaction tx;
    if (!tx) { return; }
    if (on) {
        tx.attach(CGxDevice::projectTex2d_hook{}, projectedDraw_rsPush_call{});
    } else {
        tx.detach(CGxDevice::projectTex2d_hook{}, projectedDraw_rsPush_call{});
    }
    tx.forceWrite<uint32_t>(projected_texture::kM2DecalPadRefAddr,
        on ? projected_texture::kM2DecalPadWideAddr : projected_texture::kM2DecalPadAddr);
    static_cast<void>(tx.commit());
}
}  // namespace

namespace {
// attached only while interactionHighlight is on
HOOKKIT_BIND(CGObject_C::hideHighlightType_hook, [](CGObject_C* self, CGObject_C::HighlightType highlight_type) {
    int result = self->hideHighlightType(highlight_type);
    misc_interaction::interact.onHighlightHidden(self, highlight_type);
    return result;
});

void applyInteractionHighlight(int enabled) {
    misc_interaction::config.highlight = enabled != 0;
    static_cast<void>(hookkit::HookTransaction::reinstallIf(CGObject_C::hideHighlightType_hook{}, enabled != 0));
    misc_interaction::interact.onHighlightToggled();
}

// one detour per objectHighlightMode other than eHlDisabled, which runs the engine's
template <ObjHlMode Mode>
void passiveHighlight(CGGameObject_C* self) {
    self->checkForPassiveHighlight();

    GameobjectTypes go_type = self->descriptors_->subtype;
    if (!self->canUse() ||
        (go_type != eGameobjectTypeChest && go_type != eGameobjectTypeGoober && go_type != eGameobjectTypeQuestgiver)) {
        return;
    }
    if constexpr (Mode == ObjHlMode::eHlTracked) {
        if (go_type == eGameobjectTypeQuestgiver && self->quest_model_ == nullptr) { return; }
        if (go_type == eGameobjectTypeChest) {
            if (const LockRec* lock_rec = self->getLockRec()) {
                if (lock_rec->type[0] == LockRec::eLockKeySkill) { return; }  // gathering node
            }
        }
    }
    self->highlight_mask_ |= CGObject_C::eHighlightMaskPassiveLootGlow;
    self->showLootEffect();
}
}  // namespace

namespace {
constexpr int kEnginePortraitRes = 64;
int portrait_res = kEnginePortraitRes;

void applyPortraitRes(int res) {
    portrait_res = static_cast<int>(std::bit_ceil(static_cast<unsigned int>(res)));

    CTexture*& depth = game_ui::portrait_depth_texture;
    if (depth == nullptr || std::cmp_less_equal(portrait_res, depth->width_)) { return; }
    const auto size = static_cast<uint32_t>(portrait_res);
    // the engine's flags as AllocAndRegister stored them; it re-derives filter and anisotropy the same way again
    const uint32_t flags = depth->creation_flags_.packed;
    auto* callback = reinterpret_cast<void*>(game_ui::kPortraitDepthCallbackAddr);
    if (CTexture* grown =
            CTexture::allocAndRegister{}(0, size, size, 0x18, 12, 12, flags, nullptr, callback, "PortraitDepth", 1)) {
        CHandle::close{}(reinterpret_cast<CHandle*>(std::exchange(depth, grown)));
    }
}

HOOKKIT_NAMED_BIND_RAW(portraitInitialize_site, 0x006180E0, 0x006180E5) {
    constexpr uintptr_t kJmpback = portraitInitialize_site::target();
    const auto res = reinterpret_cast<uintptr_t>(&portrait_res);
    return CallsiteTrampolineBuilder{}.assertOnBuildFailure().build(
        jmpTo(kJmpback, movRegAbs(Reg::eDx, res), pushReg(Reg::eDx), pushReg(Reg::eDx), pushReg(Reg::eSi)));
};

HOOKKIT_NAMED_BIND_RAW(portraitRender_site, 0x00619B6A, 0x00619B72) {
    constexpr uintptr_t kJmpback = portraitRender_site::target();
    const uintptr_t size = HOOKKIT_LAMBDA_ADDR([] {
        if (game_ui::portrait_use_render_target == 0) { return kEnginePortraitRes; }
        const CTexture* depth = game_ui::portrait_depth_texture;
        return depth != nullptr ? std::min<int>(portrait_res, depth->width_) : portrait_res;
    });
    return CallsiteTrampolineBuilder{}.assertOnBuildFailure().build(
        size, jmpTo(kJmpback, pushImm(2), pushImm(2), pushReg(Reg::eAx), pushReg(Reg::eAx)), 0);
};
}  // namespace

namespace {
void applyChatLogStamp(int enabled) {
    static std::array<char, MAX_PATH> chat_log_path{};

    const char* path;
    if (enabled != 0) {
        auto [ptr, count] = std::format_to_n(
            chat_log_path.data(), chat_log_path.size() - 1, "Logs\\{}WoWChatLog.txt", utils::sessionStamp());
        *ptr = '\0';
        path = chat_log_path.data();
    } else {
        path = game_ui::kDefaultChatLogFile;
    }

    game_ui::log_file_names[game_ui::eLogChat] = path;
}

void applyCombatLogStamp(int enabled) {
    static std::array<char, MAX_PATH> combat_log_path{};

    const char* path;
    if (enabled != 0) {
        auto [ptr, count] = std::format_to_n(
            combat_log_path.data(), combat_log_path.size() - 1, "Logs\\{}WoWCombatLog.txt", utils::sessionStamp());
        *ptr = '\0';
        path = combat_log_path.data();
    } else {
        path = game_ui::kDefaultCombatLogFile;
    }

    game_ui::log_file_names[game_ui::eLogCombat] = path;
}

// 12340 client, checked against the user's executable. The four Lua entries
// retain their native macro/protected-action gate; the cycler and its shared
// candidate predicate are instrumented only while one of those entries runs.
HOOKKIT_HOOK_HANDLE(pvpTargetNearest, 0x00525AD0, hookkit::Conv::eCdecl, int, LuaState*);
HOOKKIT_HOOK_HANDLE(tabEnemyPlayer, 0x00525B10, hookkit::Conv::eCdecl, int, LuaState*);
HOOKKIT_HOOK_HANDLE(tabFriend, 0x00525B50, hookkit::Conv::eCdecl, int, LuaState*);
HOOKKIT_HOOK_HANDLE(tabFriendPlayer, 0x00525B90, hookkit::Conv::eCdecl, int, LuaState*);
HOOKKIT_HOOK_HANDLE(tabCycler, 0x00524FC0, hookkit::Conv::eCdecl, void, int, int);
HOOKKIT_HOOK_HANDLE(tabScanCandidate, 0x00524440, hookkit::Conv::eCdecl, int, guid_t, CGUnit_C*);
struct NativeTabCandidate { guid_t guid; float distance_sq; uint32_t priority; };
static_assert(sizeof(NativeTabCandidate) == 16);
inline constexpr hookkit::WildAbi<3> kTabOriginalAbi{{
    hookkit::ArgLoc::inReg(hookkit::Reg::eCx),
    hookkit::ArgLoc::inReg(hookkit::Reg::eDx),
    hookkit::ArgLoc::inReg(hookkit::Reg::eAx)}};
// This independent invoker is pointed at the filter hook's original trampoline.
HOOKKIT_HOOK_WILD_HANDLE(tabOriginalFilter, 0x00518E40, hookkit::Conv::eUsercall, int, kTabOriginalAbi,
    CGUnit_C*, CGUnit_C*, int);
// Capture the incoming stack only in the detour endpoint. Never invoke this
// hook through operator(): eSp is meaningful only at the original call site.
inline constexpr hookkit::WildAbi<4> kTabFilterAbi{{
    hookkit::ArgLoc::inReg(hookkit::Reg::eCx),
    hookkit::ArgLoc::inReg(hookkit::Reg::eDx),
    hookkit::ArgLoc::inReg(hookkit::Reg::eAx),
    hookkit::ArgLoc::inReg(hookkit::Reg::eSp)}};
HOOKKIT_HOOK_WILD_HANDLE(tabFilter, 0x00518E40, hookkit::Conv::eUsercall, int, kTabFilterAbi,
    CGUnit_C*, CGUnit_C*, int, const uintptr_t*);

enum class TabSide { none, enemy, friendly };
inline thread_local TabSide active_tab_side = TabSide::none;

inline uint32_t pvp_target_hook_calls = 0;
inline uint32_t pvp_target_candidate_count = 0;
inline uint32_t tab_filter_scoped_calls = 0;
inline uint32_t tab_filter_matched_calls = 0;
inline uint32_t tab_filter_rejected = 0;
inline uint32_t tab_priority_rewritten = 0;
inline uintptr_t tab_filter_last_return = 0;
inline LONG pvp_target_hook_error = 0;
// A recent direct hostile interaction is a conservative proxy for open-world
// player-vs-player combat. It expires even if unrelated PvE combat continues.
inline bool pvp_world_event_seen = false;
inline DWORD pvp_world_last_event = 0;
inline constexpr DWORD kPvpWorldEventLifetimeMs = 15000;

bool pvpTargetContext(CGPlayer_C* player) {
    const auto* map = client_db::getRowById<MapRec>("map", game_ui::current_map_id);
    if (map != nullptr && (map->instance_type == 3 || map->instance_type == MapRec::kInstanceArena)) { return true; }
    return pvp_world_event_seen && (player->getValue<uint32_t>(eUnitFieldFlags) & eUnitFlagInCombat) != 0 &&
        GetTickCount() - pvp_world_last_event <= kPvpWorldEventLifetimeMs;
}

int luaPvpTargetNote(LuaState* l) {
    if (!game_ui::isInWorld() || extensions::console::kCvarRegistry->ref<"TargetPriorityPvp", int>() != 3) { return 0; }
    const char* raw = lua::toString(l, 1);
    if (raw == nullptr) { return 0; }
    const guid_t guid = object_mgr::string2Guid(raw);
    auto* player = object_mgr::get<CGPlayer_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
    auto* enemy = object_mgr::get<CGPlayer_C>(guid, eTypemaskPlayer);
    constexpr uint32_t kPvpFlag = 0x00000100; // UNIT_FIELD_BYTES_2 byte 1, bit 0
    if (player != nullptr && enemy != nullptr && enemy->type_id_ == eTypeidPlayer &&
        (enemy->getValue<uint32_t>(eUnitFieldBytes2) & kPvpFlag) != 0 && player->canAttack(enemy)) {
        pvp_world_event_seen = true;
        pvp_world_last_event = GetTickCount();
    }
    return 0;
}

int luaPvpTargetReset(LuaState*) {
    pvp_world_event_seen = false;
    return 0;
}


// During the native cycler only, make its historical short rear-range equal
// to its normal range. The scoped candidate predicate supplies the new cone.
// 0x9fe7fc has just one code reference in the inspected executable (524553).
struct TabScope {
    TabSide previous;
    float old_rear_range;
    bool patched;
    explicit TabScope(TabSide side) : previous(active_tab_side),
        old_rear_range(*reinterpret_cast<const float*>(0x009FE7FC)), patched(false) {
        active_tab_side = side;
        const float full_range = *reinterpret_cast<const float*>(game_ui::kTabTargetRangeCapSqAddr);
        patched = hookkit::forceWrite<float>(0x009FE7FC, full_range);
        // Preserve native cycling while the character moves. Expire the native
        // snapshot when configuration/side changes; otherwise its existing
        // expiry policy applies, while each cached candidate is rechecked.
        static float last_angle = -1.0f, last_close_angle = -1.0f, last_close_range = -1.0f;
        static int last_priority = -1;
        static TabSide last_side = TabSide::none;
        if (game_ui::isInWorld()) {
            const float angle = side == TabSide::enemy ?
                extensions::console::kCvarRegistry->ref<"tabTargetEnemyAngle", float>() :
                extensions::console::kCvarRegistry->ref<"tabTargetFriendlyAngle", float>();
            const float close_angle = side == TabSide::enemy ?
                extensions::console::kCvarRegistry->ref<"tabTargetEnemyCloseAngle", float>() :
                extensions::console::kCvarRegistry->ref<"tabTargetFriendlyCloseAngle", float>();
            const float close_range = side == TabSide::enemy ?
                extensions::console::kCvarRegistry->ref<"tabTargetEnemyCloseRange", float>() :
                extensions::console::kCvarRegistry->ref<"tabTargetFriendlyCloseRange", float>();
            const int priority = side == TabSide::enemy ?
                extensions::console::kCvarRegistry->ref<"tabTargetEnemyPriority", int>() : 0;
            if (last_angle != angle || last_side != side || last_close_angle != close_angle ||
                last_close_range != close_range || last_priority != priority) {
                *reinterpret_cast<uint32_t*>(0x00BD08CC) = 0; // expire native snapshot
                last_angle = angle; last_side = side; last_close_angle = close_angle;
                last_close_range = close_range; last_priority = priority;
            }
        }
    }
    ~TabScope() {
        if (patched) { hookkit::forceWrite<float>(0x009FE7FC, old_rear_range); }
        active_tab_side = previous;
    }
};

HOOKKIT_BIND(pvpTargetNearest_hook, [](LuaState* l) {
    ++pvp_target_hook_calls;
    pvp_target_candidate_count = 0;
    TabScope scope(TabSide::enemy);
    return pvpTargetNearest{}(l);
});
HOOKKIT_BIND(tabEnemyPlayer_hook, [](LuaState* l) {
    TabScope scope(TabSide::enemy); return tabEnemyPlayer{}(l);
});
HOOKKIT_BIND(tabFriend_hook, [](LuaState* l) {
    TabScope scope(TabSide::friendly); return tabFriend{}(l);
});
HOOKKIT_BIND(tabFriendPlayer_hook, [](LuaState* l) {
    TabScope scope(TabSide::friendly); return tabFriendPlayer{}(l);
});

HOOKKIT_BIND(tabFilter_hook, [](CGUnit_C* origin, CGUnit_C* candidate, int mode, const uintptr_t* entry_stack) {
    tabOriginalFilter::target.store(tabFilter::target.load());
    if (!tabOriginalFilter{}(origin, candidate, mode)) return 0;
    if (active_tab_side == TabSide::none || entry_stack == nullptr) return 1;
    ++tab_filter_scoped_calls;
    // hookkit's current eSp endpoint materializes original ESP + 4, not ESP:
    // push esp saves the pre-push value, and the shim adds bytes_pushed + 4.
    // The original call's return address is therefore one word before it.
    const uintptr_t caller = entry_stack[-1];
    tab_filter_last_return = caller;
    // Only the cycler's scan and snapshot-recheck callsites. Nested unrelated
    // target-by-name or other uses of the shared predicate stay untouched.
    if (caller != 0x0052448B && caller != 0x00525216) return 1;
    ++tab_filter_matched_calls;
    // Origin may be a vehicle; use actual player facing, matching custom PvP.
    auto* player = object_mgr::get<CGPlayer_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
    if (player == nullptr || candidate == nullptr) return 0;
    Vec3f pos, other; player->getPosition(pos); candidate->getPosition(other);
    const float angle = active_tab_side == TabSide::enemy ?
        extensions::console::kCvarRegistry->ref<"tabTargetEnemyAngle", float>() :
        extensions::console::kCvarRegistry->ref<"tabTargetFriendlyAngle", float>();
    const float dx = other.x - pos.x, dy = other.y - pos.y, dz = other.z - pos.z;
    const float close_angle = active_tab_side == TabSide::enemy ?
        extensions::console::kCvarRegistry->ref<"tabTargetEnemyCloseAngle", float>() :
        extensions::console::kCvarRegistry->ref<"tabTargetFriendlyCloseAngle", float>();
    const float close_range = active_tab_side == TabSide::enemy ?
        extensions::console::kCvarRegistry->ref<"tabTargetEnemyCloseRange", float>() :
        extensions::console::kCvarRegistry->ref<"tabTargetFriendlyCloseRange", float>();
    const bool eligible = pvp_target_prototype::inTargetCones(dx, dy, player->getFacing(),
        dx*dx + dy*dy + dz*dz, angle, close_angle, close_range);
    if (eligible) return 1;
    ++tab_filter_rejected;
    return 0;
});

// The native scan appends {GUID, distance squared, priority} to this array.
// Set the priority flag only on the entry just appended, leaving the native
// eligibility, distance sorting and selection/cycling logic intact. The native
// comparator puts priority 1 before 0, then sorts by distance.
HOOKKIT_BIND(tabScanCandidate_hook, [](guid_t guid, CGUnit_C* origin) {
    if (active_tab_side == TabSide::none) return tabScanCandidate{}(guid, origin);
    const uint32_t before = *reinterpret_cast<const uint32_t*>(0x00BD0C00);
    const int result = tabScanCandidate{}(guid, origin);
    const uint32_t after = *reinterpret_cast<const uint32_t*>(0x00BD0C00);
    auto* entries = *reinterpret_cast<NativeTabCandidate**>(0x00BD0C04);
    if (after == before + 1 && entries != nullptr && entries[before].guid == guid) {
        auto& entry = entries[before];
        ++tab_priority_rewritten;
        if (active_tab_side == TabSide::enemy &&
            extensions::console::kCvarRegistry->ref<"tabTargetEnemyPriority", int>() == 0) {
            entry.priority = 1; // nearest across both cones
        } else {
            auto* player = object_mgr::get<CGPlayer_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
            auto* unit = object_mgr::get<CGUnit_C>(guid, eTypemaskUnit);
            if (player == nullptr || unit == nullptr) { entry.priority = 0; }
            else {
                Vec3f pos, other; player->getPosition(pos); unit->getPosition(other);
                const float angle = active_tab_side == TabSide::enemy ?
                    extensions::console::kCvarRegistry->ref<"tabTargetEnemyAngle", float>() :
                    extensions::console::kCvarRegistry->ref<"tabTargetFriendlyAngle", float>();
                entry.priority = pvp_target_prototype::inForwardCone(other.x - pos.x, other.y - pos.y,
                    player->getFacing(), angle) ? 1 : 0;
            }
        }
    }
    return result;
});

HOOKKIT_BIND(tabCycler_hook, [](int reverse, int mode) {
    if (active_tab_side != TabSide::enemy || mode != 1 || !game_ui::isInWorld() ||
        extensions::console::kCvarRegistry->ref<"TargetPriorityPvp", int>() != 3) {
        tabCycler{}(reverse, mode); return;
    }
    auto* player = object_mgr::get<CGPlayer_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
    if (player == nullptr || !pvpTargetContext(player)) { tabCycler{}(reverse, mode); return; }
    const float angle = extensions::console::kCvarRegistry->ref<"tabTargetEnemyAngle", float>();
    const float facing = player->getFacing();
    const float range = extensions::console::kCvarRegistry->ref<"tabTargetDistance", float>();
    const float close_angle = extensions::console::kCvarRegistry->ref<"tabTargetEnemyCloseAngle", float>();
    const float close_range = extensions::console::kCvarRegistry->ref<"tabTargetEnemyCloseRange", float>();
    const bool narrow_first = extensions::console::kCvarRegistry->ref<"tabTargetEnemyPriority", int>() != 0;
    Vec3f pos;
    player->getPosition(pos);
    std::vector<pvp_target_prototype::Candidate> candidates;
    object_mgr::enumObjects([&](guid_t guid) {
        if (guid == player->getGuid()) { return true; }
        auto* unit = object_mgr::get<CGPlayer_C>(guid, eTypemaskPlayer);
        if (unit == nullptr || unit->type_id_ != eTypeidPlayer ||
            unit->getValue<int32_t>(eUnitFieldHealth) <= 0 || !unit->canBeTargetted() ||
            !player->canAttack(unit)) { return true; }
        Vec3f enemy_pos;
        unit->getPosition(enemy_pos);
        const float distance_sq = static_cast<float>(unit->getDistanceToPosSq(&pos));
        const float dx = enemy_pos.x - pos.x, dy = enemy_pos.y - pos.y;
        if (!pvp_target_prototype::inTargetCones(dx, dy, facing, distance_sq, angle, close_angle, close_range)) { return true; }
        if (distance_sq <= range * range) {
            candidates.push_back({guid, distance_sq, pvp_target_prototype::inForwardCone(dx, dy, facing, angle)});
        }
        return true;
    });
    pvp_target_candidate_count = static_cast<uint32_t>(candidates.size());
    const guid_t chosen = pvp_target_prototype::select(candidates, object_mgr::getTargetGuid(), reverse, narrow_first);
    if (chosen != 0) { game_ui::target{}(chosen); }
});

// Both hooks are installed at startup because the cone applies even with PvP
// mode off. The CVar is read at each cycler invocation.
void applyPvpTargetMode(int, bool) {}

int luaPvpTabDebug(LuaState* l) {
    lua::pushBoolean(l, pvpTargetNearest_hook::attached.load());
    lua::pushNumber(l, pvp_target_hook_error);
    lua::pushNumber(l, pvp_target_hook_calls);
    lua::pushNumber(l, pvp_target_candidate_count);
    return 4;
}

int luaTabConeDebug(LuaState* l) {
    lua::pushBoolean(l, pvpTargetNearest_hook::attached.load());
    lua::pushBoolean(l, tabFilter_hook::attached.load());
    lua::pushBoolean(l, tabCycler_hook::attached.load());
    lua::pushNumber(l, tab_filter_scoped_calls);
    lua::pushNumber(l, tab_filter_matched_calls);
    lua::pushNumber(l, tab_filter_rejected);
    lua::pushNumber(l, tab_filter_last_return);
    lua::pushBoolean(l, tabScanCandidate_hook::attached.load());
    lua::pushNumber(l, tab_priority_rewritten);
    return 9;
}

void applyTabTargetDistance(float distance, bool changed) {
    if (!changed) { return; }
    hookkit::forceWrite<float>(game_ui::kTabTargetRangeCapSqAddr, distance * distance);
}

void applyObjHlMode(int mode, bool changed) {
    auto new_mode = static_cast<ObjHlMode>(mode);

    using Hook = CGGameObject_C::checkForPassiveHighlight_hook;
    void* detour = nullptr;
    if (new_mode == eHlAlways) {
        detour = Hook::staticDetour<passiveHighlight<eHlAlways>>();
    } else if (new_mode == eHlTracked) {
        detour = Hook::staticDetour<passiveHighlight<eHlTracked>>();
    }
    const bool switched = Hook::attached.load() ? Hook::resolveDetour() != detour : detour != nullptr;
    if (switched && hookkit::HookTransaction::reinstall(Hook{}, detour) != NO_ERROR) { return; }
    if (!changed && !switched) { return; }

    if (guid_t player_guid = object_mgr::getPlayerGuid();
        object_mgr::get<CGPlayer_C>(player_guid, eTypemaskPlayer) != nullptr) {
        object_mgr::enumObjects([&](guid_t guid) {
            if (guid < 0x1000) { return true; }

            auto* go = object_mgr::get<CGGameObject_C>(guid, eTypemaskGameobject);
            if (go == nullptr || go->type_id_ != eTypeidGameobject) { return true; }

            if (new_mode != eHlDisabled) {
                CGGameObject_C::checkForPassiveHighlight_hook::viaDetour(go);
            } else {
                go->checkForPassiveHighlight();
            }
            return true;
        });
    }
}
}  // namespace

namespace {
enum ChatBubbleModeFlags : int {
    eBubblesRaid = 0x1,
    eBubblesRaidWarning = 0x2,
    eBubblesBattleground = 0x4,
    eBubblesWhisper = 0x8,
    eBubblesGuild = 0x10,
    eBubblesModeMax = 0x1F,
};

struct ChatBubbleSettings {
    int mode = 0;
    int channels = 0;
    bool with_plates = false;
    bool self = true;
    bool late = false;
    int32_t extra_duration_ms = 0;
    float placement = 0.0f;
    float placement_plate = 15.0f;

    [[nodiscard]]
    bool typeShown(ChatType type) const {
        if (const CVar* cvar = chat::bubbleCVar(type)) { return cvar->int_value_ != 0; }
        switch (type) {
            case eChatTypeRaid:
            case eChatTypeRaidLeader:
                return (mode & eBubblesRaid) != 0;
            case eChatTypeRaidWarning:
                return (mode & eBubblesRaidWarning) != 0;
            case eChatTypeBattleground:
            case eChatTypeBattlegroundLeader:
                return (mode & eBubblesBattleground) != 0;
            case eChatTypeWhisper:
            case eChatTypeWhisperForeign:
                return (mode & eBubblesWhisper) != 0;
            case eChatTypeGuild:
            case eChatTypeOfficer:
                return (mode & eBubblesGuild) != 0;
            default:
                return false;
        }
    }

    // none when the speaker gets no bubble for this message
    [[nodiscard]]
    std::optional<ColorBGRA<>> bubbleColor(
        guid_t speaker, ChatType type, const char* text, const char* channel_name) const {
        if (text == nullptr || *text == '\0') { return std::nullopt; }
        if (!self && speaker == object_mgr::getPlayerGuid()) { return std::nullopt; }
        if (type != eChatTypeChannel) {
            if (!typeShown(type)) { return std::nullopt; }
            return chat::messageColor(type);
        }
        // by name, not AddChatMessage's own lookup: the Lua events since may have left a channel and moved the array
        const chat::ChatChannel* channel = chat::findChannel(channel_name);
        if (channel == nullptr) { return std::nullopt; }
        const int32_t id = channel->zone_channel_id;
        if (id < 0 || id >= 32 || (channels & (1 << id)) == 0) { return std::nullopt; }
        return chat::messageColor(type, channel);
    }
};

ChatBubbleSettings chat_bubble_settings;

// a message whose speaker gets its bubble once loaded, while the bubble would still be up
struct LateBubble {
    guid_t speaker{};
    ColorBGRA<> color;
    uint32_t received{};
    int32_t duration{};
    std::string text;
};

struct LateBubbles {
    TSGrowableArray<LateBubble> list{.chunk = 32};

    // one per speaker, the newest
    void add(guid_t speaker, const char* text, const ColorBGRA<>& color) {
        const uint32_t now = os::getAsyncTimeMs{}();
        list.erase_if([speaker, now](const LateBubble& late) {
            return late.speaker == speaker || CGChatBubbleFrame::timedOut(late.received, late.duration, now);
        });
        const int32_t duration =
            CGChatBubbleFrame::computeDuration(text, false) + chat_bubble_settings.extra_duration_ms;
        list.push_back({.speaker = speaker, .color = color, .received = now, .duration = duration, .text = text});
    }

    void drop(guid_t speaker) {
        list.erase_if([speaker](const LateBubble& late) { return late.speaker == speaker; });
    }

    // every frame while any wait: speakers loaded since get their bubble, timed out messages go
    void showAll() {
        if (list.empty()) { return; }
        auto* player = object_mgr::get<CGPlayer_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
        CGWorldFrame* world_frame = CGWorldFrame::get();
        if (player == nullptr || world_frame == nullptr) { return; }
        const uint32_t now = os::getAsyncTimeMs{}();
        list.erase_if([player, world_frame, now](const LateBubble& late) {
            if (CGChatBubbleFrame::timedOut(late.received, late.duration, now)) { return true; }
            auto* unit = object_mgr::get<CGUnit_C>(late.speaker, eTypemaskUnit);
            if (unit == nullptr || unit->world_obj_ == nullptr) { return false; }
            if (unit->nameplate_ != nullptr && !chat_bubble_settings.with_plates) { return false; }
            unit->showChatBubble(world_frame, player, late.text.c_str(), late.color, late.received,
                chat_bubble_settings.extra_duration_ms);
            return true;
        });
    }

    void clear() { list.clear(); }
};

LateBubbles late_bubbles;

// AddChatMessage's push text; push type; call ChatBubbleShow, the function's only caller
HOOKKIT_NAMED_BIND_RAW(chatBubbleShow_site, 0x0050A96E, 0x0050A975) {
    constexpr uintptr_t kJmpback = chatBubbleShow_site::target();
    const uintptr_t show_chat_bubble = HOOKKIT_LAMBDA_ADDR([](CGUnit_C* self, ChatType type, const char* text,
                                                               const char* channel_name) {
        const ChatBubbleSettings& s = chat_bubble_settings;
        const guid_t guid = self->getGuid();
        const std::optional<ColorBGRA<>> color = s.bubbleColor(guid, type, text, channel_name);
        if (!color || (self->nameplate_ != nullptr && !s.with_plates)) { return; }
        if (s.late) { late_bubbles.drop(guid); }
        if (self->world_obj_ == nullptr) {
            if (s.late) { late_bubbles.add(guid, text, *color); }
            return;
        }

        auto* player = object_mgr::get<CGPlayer_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
        if (player == nullptr || (!s.late && !self->inChatBubbleShowRange(player))) { return; }
        self->showChatBubble(CGWorldFrame::get(), player, text, *color, os::getAsyncTimeMs{}(), s.extra_duration_ms);
    });
    return CallsiteTrampolineBuilder{}
        .step(pushMem(Reg::eBp, 0x18))  // channel name
        .step(pushReg(Reg::eAx))
        .step(pushReg(Reg::eDi))
        .step(pushReg(Reg::eCx))
        .assertOnBuildFailure()
        .build(show_chat_bubble, jmpTo(kJmpback));
};

// AddChatMessage's speaker lookup for the bubble
HOOKKIT_NAMED_BIND_RAW(chatBubbleSpeaker_site, 0x0050A911, {"found", 0x0050A91A}, {"missing", 0x0050A975}) {
    const uintptr_t keep_late = HOOKKIT_LAMBDA_ADDR(
        [](CGUnit_C* unit, guid_t speaker, ChatType type, const char* text, const char* channel_name) {
            if (unit == nullptr && speaker != 0 && type != eChatTypeMonsterSay && type != eChatTypeMonsterYell) {
                if (const std::optional<ColorBGRA<>> color =
                        chat_bubble_settings.bubbleColor(speaker, type, text, channel_name)) {
                    late_bubbles.add(speaker, text, *color);
                }
            }
            return unit;
        });
    constexpr uintptr_t kFound = chatBubbleSpeaker_site::target("found");
    constexpr uintptr_t kMissing = chatBubbleSpeaker_site::target("missing");
    return CallsiteTrampolineBuilder{}
        .scratchReg(Reg::eDx)  // eax holds the unit until it's pushed
        .step(addReg(Reg::eSp, 0x14))
        .step(pushMem(Reg::eBp, 0x18))     // channel name
        .step(pushLea(Reg::eBp, -0x100C))  // translated text
        .step(pushReg(Reg::eDi))           // type
        .step(pushMem(Reg::eBp, 0x28))     // sender guid
        .step(pushMem(Reg::eBp, 0x24))
        .step(pushReg(Reg::eAx))
        .assertOnBuildFailure()
        .build(keep_late, branchOnResult(jmpTo(kFound), jmpTo(kMissing), movRegReg(Reg::eCx, Reg::eAx)));
};

HOOKKIT_NAMED_BIND_RAW(nameBubbleGate_site, 0x00729D00, {"hidden", 0x00729F31}, {"shown", 0x00729D0D}) {
    const uintptr_t hides_name = HOOKKIT_LAMBDA_ADDR([](const CGUnit_C* unit) {
        const CGChatBubbleFrame* bubble = unit->chat_bubble_;
        return bubble != nullptr && !bubble->held();
    });
    constexpr uintptr_t kHidden = nameBubbleGate_site::target("hidden");
    constexpr uintptr_t kShown = nameBubbleGate_site::target("shown");
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(pushReg(Reg::eSi))  // unit
        .build(hides_name, branchOnResult(ResultWidth::eByte, jmpTo(kHidden), jmpTo(kShown)));
};

// raised in yards over the head, or sitting on the speaker's drawn plate
HOOKKIT_BIND(CGChatBubbleFrame::render_hook, [](CGChatBubbleFrame* self, CGWorldFrame* wf) {
    const auto* unit = object_mgr::get<CGUnit_C>(self->unit_, eTypemaskUnit);
    if (unit == nullptr || self->position_valid_ == 0) { return; }

    const CGNamePlateFrame* plate = unit->nameplate_;
    const bool on_plate = chat_bubble_settings.with_plates && plate != nullptr && plate->is_drawn_ != 0;
    Vec3f world = self->world_position_;
    if (!on_plate) { world.z += chat_bubble_settings.placement; }

    Vec3f screen{};
    int mask = 0;
    wf->getScreenCoords(&world, &screen, &mask);
    if (mask == 0) { return; }
    if (on_plate) {
        const Rectf& rect = plate->rect_;
        screen.x = (rect.left + rect.right) * 0.5f - wf->rect_.left;
        screen.y = rect.top - wf->rect_.bottom + chat_bubble_settings.placement_plate * math::ddcPerUiUnit();
    }
    self->place(wf, screen);
});

void applyChatBubbles() {
    const auto& cvars = *extensions::console::kCvarRegistry;
    const float range = cvars.get<"chatBubblesDistance", float>();
    ChatBubbleSettings& s = chat_bubble_settings;
    s.mode = cvars.get<"chatBubblesDisplayMode", int>();
    s.channels = cvars.get<"chatBubblesChannels", int>();
    s.with_plates = cvars.get<"chatBubblesNameplates", int>() != 0;
    s.self = cvars.get<"chatBubblesSelf", int>() != 0;
    s.late = cvars.get<"chatBubblesLate", int>() != 0;
    s.extra_duration_ms = static_cast<int32_t>(std::lround(cvars.get<"chatBubblesExtraDuration", float>() * 1000.0f));
    s.placement = cvars.get<"chatBubblesPlacement", float>();
    s.placement_plate = cvars.get<"chatBubblesPlacementNameplate", float>();

    CGChatBubbleFrame::engine_range_sq = range * range;
    CGChatBubbleFrame::max_width = CGChatBubbleFrame::kEngineMaxWidth * cvars.get<"chatBubblesWidthScale", float>();
    // jz -> jmp
    hookkit::forceWrite(CGChatBubbleFrame::kNamePlateRemoveJzAddr, s.with_plates ? uint8_t{0xEB} : uint8_t{0x74});
    const bool show_site = s.with_plates || !s.self || s.late || s.mode != 0 || s.channels != 0 ||
        range != CGChatBubbleFrame::kEngineRange || s.extra_duration_ms != 0;
    static_cast<void>(hookkit::HookTransaction::reinstallIf(chatBubbleShow_site{}, show_site));
    if (!s.late) { late_bubbles.clear(); }
    static_cast<void>(hookkit::HookTransaction::reinstallIf(chatBubbleSpeaker_site{}, s.late));
    static_cast<void>(hookkit::HookTransaction::reinstallIf(nameBubbleGate_site{}, show_site));
    static_cast<void>(
        hookkit::HookTransaction::reinstallIf(CGChatBubbleFrame::render_hook{}, s.placement != 0.0f || s.with_plates));
}

int luaFlashWindow(LuaState*) {
    if (HWND hwnd = os::getGameWindow()) { FlashWindow(hwnd, FALSE); }
    return 0;
}

int luaIsWindowFocused(LuaState* l) {
    HWND hwnd = os::getGameWindow();
    if (hwnd == nullptr || GetForegroundWindow() != hwnd) { return 0; }
    lua::pushNumber(l, 1.0);
    return 1;
}

int luaFocusWindow(LuaState*) {
    if (HWND hwnd = os::getGameWindow()) { SetForegroundWindow(hwnd); }
    return 0;
}

int luaCopyToClipboard(LuaState* l) {
    const char* str = lua::checkString(l, 1);
    if (str != nullptr) {
        const std::string_view text{str};
        if (!text.empty()) { utils::copyToClipboardU8(str, nullptr); }
    }
    return 0;
}

int luaCaptureFrame(LuaState* l) {
    CSimpleFrame* frame = lua::toFrame(l);
    if (frame == nullptr) { return 0; }
    if (frame == CGWorldFrame::get()) {
        misc_capture_frame::frame_capture.captureFailed("FRAMECAPTURE_WORLD_FRAME");
        return 0;
    }
    misc_capture_frame::CaptureRequest request{.frame = frame};
    if (lua::isNumber(l, 2)) {
        request.longest_side = static_cast<float>(lua::toNumber(l, 2));
    } else if (lua::isString(l, 2)) {
        const std::string_view text = lua::toString(l, 2);
        const bool is_scale = !text.empty() && (text.back() == 'x' || text.back() == 'X');
        const std::string_view number = is_scale ? text.substr(0, text.size() - 1) : text;
        const char* const last = std::to_address(number.end());
        double value = 0.0;
        const auto [ptr, ec] = std::from_chars(number.data(), last, value);
        if (ec != std::errc{} || ptr != last || !(value > 0.0)) {
            misc_capture_frame::frame_capture.captureFailed(
                "FRAMECAPTURE_INVALID_SIZE", {misc_capture_frame::fmt::fromString(text)});
            return 0;
        }
        (is_scale ? request.scale : request.longest_side) = static_cast<float>(value);
    }
    misc_capture_frame::frame_capture.pending = request;
    misc_capture_frame::updateCaptureHooks();
    return 0;
}

int luaOpenMisc(LuaState* l) {
    static constexpr std::array<lua::LuaLReg, 10> kFuncs = {{
        {.name = "PvpTabDebug", .func = luaPvpTabDebug},
        {.name = "TabConeDebug", .func = luaTabConeDebug},
        {.name = "PvpTargetNote", .func = luaPvpTargetNote},
        {.name = "PvpTargetReset", .func = luaPvpTargetReset},
        {.name = "FlashWindow", .func = luaFlashWindow},
        {.name = "IsWindowFocused", .func = luaIsWindowFocused},
        {.name = "FocusWindow", .func = luaFocusWindow},
        {.name = "CopyToClipboard", .func = luaCopyToClipboard},
        {.name = "QueueInteract", .func = luaQueueInteract},
        {.name = "CaptureFrame", .func = luaCaptureFrame},
    }};
    for (const auto& [name, func] : kFuncs) {
        lua::pushCFunction(l, func);
        lua::setGlobal(l, name);
    }
    return 0;
}

void onEnterWorld() {
    lua::registerSlashCommand("INTERACTCMD", "/interact", interactFunctionC);
    CGUIBindings::get()->registerBinding("AWESOME_KEYBIND", "INTERACTIONKEYBIND", "Interaction Button",
        "AWESOME_WOTLK_KEYBINDS", "Awesome Wotlk Keybinds", "QueueInteract()");
    static_cast<void>(framescript::execute{}(misc_capture_frame_lua::kFrameCaptureCommands, "FrameCapture", nullptr));
    // WotLK 3.3.5 combat log arguments: timestamp, event, source GUID/name/flags,
    // destination GUID/name/flags. This observes events only; it performs no targeting.
    static constexpr char kPvpTargetEvents[] = R"lua(
if not AwesomePvpTabTracker then
    local f = CreateFrame("Frame", "AwesomePvpTabTracker")
    f:RegisterEvent("COMBAT_LOG_EVENT_UNFILTERED")
    f:RegisterEvent("PLAYER_REGEN_ENABLED")
    f:SetScript("OnEvent", function(self, event, ...)
        if event == "PLAYER_REGEN_ENABLED" then PvpTargetReset(); return end
        local _, kind, source, _, sourceFlags, dest, _, destFlags = ...
        if not kind then return end
        local hostileEvent = kind:find("_DAMAGE$") or kind:find("_MISSED$") or
            kind == "SPELL_AURA_APPLIED" or kind == "SPELL_AURA_REFRESH" or
            kind == "SPELL_INTERRUPT" or kind == "SPELL_DISPEL" or
            kind == "SPELL_DRAIN" or kind == "SPELL_LEECH"
        if not hostileEvent then return end
        local me, pet = UnitGUID("player"), UnitGUID("pet")
        local enemy, flags
        if source and (source == me or (pet and source == pet)) then enemy, flags = dest, destFlags
        elseif dest and (dest == me or (pet and dest == pet)) then enemy, flags = source, sourceFlags end
        if enemy and flags and bit.band(flags, COMBATLOG_OBJECT_TYPE_PLAYER) ~= 0 and
            bit.band(flags, COMBATLOG_OBJECT_REACTION_HOSTILE) ~= 0 then PvpTargetNote(enemy) end
    end)
end
)lua";
    static_cast<void>(framescript::execute{}(kPvpTargetEvents, "PvpTabTracker", nullptr));

    if (LuaState* l = lua::getLuaState()) {
        const char* chat_path = game_ui::log_file_names[game_ui::eLogChat];
        std::string chat_msg = std::string("Chat being logged to ") + ((chat_path != nullptr) ? chat_path : "");
        lua::pushString(l, chat_msg.c_str());
        lua::setGlobal(l, "CHATLOGENABLED", true);

        const char* combat_path = game_ui::log_file_names[game_ui::eLogCombat];
        std::string combat_msg = std::string("Combat being logged to ") + ((combat_path != nullptr) ? combat_path : "");
        lua::pushString(l, combat_msg.c_str());
        lua::setGlobal(l, "COMBATLOGENABLED", true);
    }
}

void onLeaveWorld() {
    pvp_world_event_seen = false;
    misc_interaction::interact.reset();
    misc_capture_frame::frame_capture.pending = {};
    misc_capture_frame::updateCaptureHooks();
    late_bubbles.clear();
}

void onUpdate() {
    misc_interaction::interact.update();
    late_bubbles.showAll();
}
}  // namespace

void misc::initialize(hookkit::HookTransaction& tx) {
    auto& cvars = *extensions::console::kCvarRegistry;

    cvars.add<int>({
        .name = "interactionAngle",
        .init = 60,
        .min{15},
        .max{160},
        .on_change = [](int degrees) { misc_interaction::config.setAngle(degrees); }
    });
    cvars.add<int>({
        .name = "interactionMode",
        .init = 1,
        .min{0},
        .max{1},
        .on_change = [](int mode) { misc_interaction::config.cone = mode == 1; }
    });
    cvars.add<int>({
        .name = "interactionHighlight",
        .init = 1,
        .min{0},
        .max{1},
        .on_change = applyInteractionHighlight
    });
    cvars.add<int>({
        .name = "interactionMask",
        .init = static_cast<int>(misc_interaction::kInteractMaskAll),
        .min{0},
        .max{static_cast<int>(misc_interaction::kInteractMaskAll)},
        .on_change = [](int mask) {
            misc_interaction::config.mask = static_cast<uint32_t>(mask);
            misc_interaction::interact.rescanSoon();
        }
    });
    cvars.add<int>({.name = "portraitResolution", .init = 64, .min{64}, .max{2048}, .on_change = applyPortraitRes});
    cvars.add<int>({.name = "objectHighlightMode", .init = 0, .min{0}, .max{2}, .on_change = applyObjHlMode});
    cvars.add<int>({.name = "chatLogSessionKey", .init = 1, .min{0}, .max{1}, .on_change = applyChatLogStamp});
    cvars.add<int>({.name = "combatLogSessionKey", .init = 1, .min{0}, .max{1}, .on_change = applyCombatLogStamp});
    cvars.add<float>({.name = "tabTargetEnemyAngle", .init = 60.0f, .min{0.0f}, .max{360.0f}});
    cvars.add<float>({.name = "tabTargetEnemyCloseAngle", .init = 360.0f, .min{0.0f}, .max{360.0f}});
    cvars.add<float>({.name = "tabTargetEnemyCloseRange", .init = 10.0f, .min{0.0f}, .max{200.0f}});
    cvars.add<int>({.name = "tabTargetEnemyPriority", .init = 1, .min{0}, .max{1}});
    cvars.add<float>({.name = "tabTargetFriendlyAngle", .init = 60.0f, .min{0.0f}, .max{360.0f}});
    cvars.add<float>({.name = "tabTargetFriendlyCloseAngle", .init = 360.0f, .min{0.0f}, .max{360.0f}});
    cvars.add<float>({.name = "tabTargetFriendlyCloseRange", .init = 10.0f, .min{0.0f}, .max{200.0f}});
    cvars.add<int>({.name = "TargetPriorityPvp", .init = 0, .min{0}, .max{3}, .on_change = applyPvpTargetMode});
    cvars.add<float>({
        .name = "tabTargetDistance",
        .init = 41.0f,
        .min{41.0f},
        .max{200.0f},
        .on_change = applyTabTargetDistance
    });
    cvars.add<int>({.name = "projectedTextureMode", .init = 1, .min{0}, .max{1}, .on_change = applyProjectedMode});
    cvars.add<int>({.name = "groundTargetClamp", .init = 1, .min{0}, .max{1}, .on_change = applyGroundTargetClamp});
    cvars.add<int>({.name = "chatBubblesNameplates", .init = 0, .min{0}, .max{1}, .on_change = applyChatBubbles});
    cvars.add<int>({.name = "chatBubblesSelf", .init = 1, .min{0}, .max{1}, .on_change = applyChatBubbles});
    cvars.add<int>({.name = "chatBubblesLate", .init = 0, .min{0}, .max{1}, .on_change = applyChatBubbles});
    cvars.add<int>({
        .name = "chatBubblesDisplayMode",
        .init = 0,
        .min{0},
        .max{eBubblesModeMax},
        .on_change = applyChatBubbles
    });
    cvars.add<int>({
        .name = "chatBubblesChannels",
        .init = 0,
        .min{0},
        .max{chat::kBubblesChannelsMax},
        .on_change = applyChatBubbles
    });
    cvars.add<float>({
        .name = "chatBubblesDistance",
        .init = CGChatBubbleFrame::kEngineRange,
        .min{5.0f},
        .max{200.0f},
        .on_change = applyChatBubbles
    });
    cvars.add<float>({
        .name = "chatBubblesPlacement",
        .init = 0.0f,
        .min{-1.0f},
        .max{2.0f},
        .fmt = "%.2f",
        .on_change = applyChatBubbles
    });
    cvars.add<float>({
        .name = "chatBubblesPlacementNameplate",
        .init = 15.0f,
        .min{-20.0f},
        .max{150.0f},
        .on_change = applyChatBubbles
    });
    cvars.add<float>({
        .name = "chatBubblesExtraDuration",
        .init = 0.0f,
        .min{0.0f},
        .max{10.0f},
        .fmt = "%.1f",
        .on_change = applyChatBubbles
    });
    cvars.add<float>({
        .name = "chatBubblesWidthScale",
        .init = 1.0f,
        .min{0.5f},
        .max{3.0f},
        .fmt = "%.2f",
        .on_change = applyChatBubbles
    });

    extensions::console::kLuaLibRegistry->add(luaOpenMisc);

    extensions::framescript::kOnEnter->add(onEnterWorld);
    extensions::framescript::kOnLeave->add(onLeaveWorld);
    extensions::framescript::kOnUpdate->add(onUpdate);

    // Refuse all targeting hooks if this is not the inspected client layout.
    const unsigned char lua_entry[] = {0x55, 0x8b, 0xec, 0x83, 0x3d, 0x4c, 0xaf, 0xbe, 0x00, 0x00};
    const unsigned char cycler_entry[] = {0x55, 0x8b, 0xec, 0x51, 0x53, 0x56, 0x57};
    const unsigned char filter_entry[] = {0x55, 0x8b, 0xec, 0x83, 0xec, 0x10, 0x83, 0xc0, 0xff};
    const unsigned char candidate_entry[] = {0x55, 0x8b, 0xec, 0x8b, 0x45, 0x0c, 0x8b, 0x4d, 0x08};
    // Check the critical callsites and short-range operand as well as entries.
    const unsigned char scan_call[] = {0xe8, 0xb5, 0x49, 0xff, 0xff};
    const unsigned char recheck_call[] = {0xe8, 0x2a, 0x3c, 0xff, 0xff};
    const unsigned char rear_load[] = {0xd9, 0x05, 0xfc, 0xe7, 0x9f, 0x00};
    const unsigned char array_append[] = {0xb9, 0xfc, 0x0b, 0xbd, 0x00, 0xe8, 0x0a, 0xdc, 0xff, 0xff};
    const unsigned char sort_entry[] = {0x68, 0xd0, 0x31, 0x51, 0x00, 0x6a, 0x10, 0x50, 0xa1, 0x04, 0x0c, 0xbd, 0x00};
    const unsigned char comparator[] = {0x8b, 0x42, 0x0c, 0x3b, 0x41, 0x0c, 0x74, 0x0f, 0x33, 0xc9, 0x85, 0xc0};
    const auto matches = [](uintptr_t address, const void* bytes, size_t size) {
        return std::memcmp(reinterpret_cast<const void*>(address), bytes, size) == 0;
    };
    if (matches(0x525ad0, lua_entry, sizeof(lua_entry)) && matches(0x525b10, lua_entry, sizeof(lua_entry)) &&
        matches(0x525b50, lua_entry, sizeof(lua_entry)) && matches(0x525b90, lua_entry, sizeof(lua_entry)) &&
        matches(0x524fc0, cycler_entry, sizeof(cycler_entry)) && matches(0x518e40, filter_entry, sizeof(filter_entry)) &&
        matches(0x524440, candidate_entry, sizeof(candidate_entry)) &&
        matches(0x524486, scan_call, sizeof(scan_call)) && matches(0x525211, recheck_call, sizeof(recheck_call)) &&
        matches(0x524553, rear_load, sizeof(rear_load)) && matches(0x5245bc, array_append, sizeof(array_append)) &&
        matches(0x52518f, sort_entry, sizeof(sort_entry)) && matches(0x5131e1, comparator, sizeof(comparator))) {
        tx.attach(pvpTargetNearest_hook{}, tabEnemyPlayer_hook{}, tabFriend_hook{}, tabFriendPlayer_hook{},
            tabCycler_hook{}, tabFilter_hook{}, tabScanCandidate_hook{});
    } else { pvp_target_hook_error = ERROR_BAD_EXE_FORMAT; }

    tx.forceWrite<const float*>(CGChatBubbleFrame::kUpdateRangeSqRefAddr, &CGChatBubbleFrame::engine_range_sq);
    tx.forceWrite<const float*>(CGChatBubbleFrame::kInitializeMaxWidthRefAddr, &CGChatBubbleFrame::max_width);
    tx.attach(framescript::secureCmdOptionsParse_hook{}, CGWorldFrame::onLayerTrackTerrain_hook{},
        CSpell_C::cancelPendingAoeTargeting_hook{}, portraitInitialize_site{}, portraitRender_site{});
}
