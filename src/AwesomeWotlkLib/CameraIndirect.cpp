#include "CameraIndirect.h"

#include <cstddef>
#include <cstdint>

#include "Extensions.h"

#include "include/Map/CMap.h"
#include "include/World/CGWorldFrame.h"

namespace camera::indirect {
namespace {
utils::Accessor<WorldIntersectHitBuffer, struct IntersectBufTag> camera_ray_buffer;

HOOKKIT_BIND(CM2Scene::ctor_hook, [](CM2Scene* self, CM2Cache* cache) {
    CM2Scene* result = self->ctor(cache);
    CM2SceneExt::of(result)->fadeCreate();
    return result;
});

HOOKKIT_BIND(CM2Scene::dtor_hook, [](CM2Scene* self) {
    CM2SceneExt::of(self)->fadeDestroy();
    self->dtor();
});

HOOKKIT_BIND(CM2Model::ctor_hook, [](CM2Model* self) {
    CM2Model* result = self->ctor();
    CM2ModelExt::of(result)->fadeCreate();
    return result;
});

HOOKKIT_BIND(CM2Model::dtor_hook, [](CM2Model* self) {
    CM2ModelExt* model = CM2ModelExt::of(self);
    if (model->fade().phase != CM2ModelExt::FadeState::Phase::eIdle) {
        CM2SceneExt::of(CM2Scene::get())->fade().remove(model);
    }
    model->fadeDestroy();
    self->dtor();
});

// CollideCameraWithWorld's distance ray: it runs with bit 0 (M2 doodads without a collision mesh) and passes the faded
// models, and the M2 it hits (setHitTestDebug_hook's pending_hit) fades instead of stopping it. ebx keeps the hit
// flags without bit 0 for the facet box after the ray
HOOKKIT_NAMED_BIND_RAW(intersect_call, 0x006060E6, 0x00606103) {
    const uintptr_t intersect =
        HOOKKIT_LAMBDA_ADDR([](Vec3f* player_pos, Vec3f* camera_pos, Vec3f* hit_point, float* hit_distance,
                                uint32_t hit_flags, WorldIntersectHitBuffer*) {
            CM2SceneExt::FadeState& scene_state = CM2SceneExt::of(CM2Scene::get())->fade();
            scene_state.pending_hit = nullptr;

            bool result = CGWorldFrame::intersect{}(player_pos, camera_pos, hit_point, hit_distance,
                hit_flags | CGWorldFrame::eHitTestBoundingModels | kPassFadedRay, &*camera_ray_buffer);

            CM2ModelExt* hit_model = nullptr;
            if (result) {
                if (CM2ModelExt* model = scene_state.pending_hit) {
                    hit_model = model;
                    auto& fade_state = model->fade();
                    if (fade_state.phase == CM2ModelExt::FadeState::Phase::eIdle) { scene_state.push(model); }

                    model->stepAlphaTo(extensions::console::kCvarRegistry->ref<"cameraIndirectAlpha", float>());
                    fade_state.grace_timer = 0;

                    if (scene_state.actual_hit_dist < 1.0f) {
                        *hit_distance = scene_state.actual_hit_dist;
                    } else {
                        result = false;
                    }
                } else {
                    scene_state.actual_hit_dist = *hit_distance;
                }
            } else if (scene_state.fade_list == nullptr) {
                return result;
            } else {
                scene_state.actual_hit_dist = 1.0f;
            }

            const uint32_t cleanup_timer = scene_state.active_fade_count + 1;
            CM2ModelExt* prev = nullptr;
            CM2ModelExt* model = scene_state.fade_list;
            while (model != nullptr) {
                auto& model_state = model->fade();
                CM2ModelExt* next = model_state.fade_next;

                if (model_state.grace_timer > cleanup_timer && model->restoreAlpha(true)) {
                    scene_state.unlink(prev, model);
                } else {
                    if (hit_model == nullptr) {
                        model_state.phase = CM2ModelExt::FadeState::Phase::eFading;
                    } else if (model == hit_model) {
                        model_state.phase = CM2ModelExt::FadeState::Phase::eCurrent;
                    }
                    ++model_state.grace_timer;
                    prev = model;
                }
                model = next;
            }
            return result;
        });
    constexpr uintptr_t kJmp = intersect_call::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eCx)
        .step(fld1Step())
        .step(pushImm(0))
        .step(andReg(Reg::eBx, ~1))
        .step(pushReg(Reg::eBx))
        .step(fstpMem(Reg::eBp, 0x18))
        .step(pushLea(Reg::eBp, 0x18))   // hit dist
        .step(pushLea(Reg::eBp, -0x48))  // hit point
        .step(pushLea(Reg::eBp, -0x18))  // end
        .step(pushLea(Reg::eBp, -0x24))  // start
        .build(intersect, jmpTo(kJmp), 0);
};

HOOKKIT_BIND(CMap::setHitTestDebug_hook, [](WorldIntersectHitBuffer* buf, CMapBaseObj* hit_object) {
    CM2SceneExt::FadeState& scene_state = CM2SceneExt::of(CM2Scene::get())->fade();
    if (static_cast<void*>(hit_object) != &scene_state) {
        CMap::setHitTestDebug{}(buf, hit_object);
        return;
    }
    if (buf != &*camera_ray_buffer) {
        CMap::setHitTestDebug{}(buf, scene_state.raw_def);
        return;
    }

    auto* def = reinterpret_cast<CMapDoodadDef*>(scene_state.raw_def);
    constexpr uint16_t kM2Kinds = CMapBaseObj::eKindM2Doodad | CMapBaseObj::eKindM2DoodadInWmo;
    if (def == nullptr || (def->CMapBaseObj::flags_ & kM2Kinds) == 0) { return; }

    if (def->model_ == nullptr) { return; }
    scene_state.pending_hit = CM2ModelExt::of(def->model_->chainRoot());
});

// the scene's hit owner store (mov [esi+0x13C], eax) goes to raw_def, so last_hit_doodad_def_ keeps the fade state
HOOKKIT_NAMED_BIND_RAW(raycastModelsHit_site, 0x0081E0F5, 0x0081E0FB) {
    constexpr auto kRawDefSlot = static_cast<std::int32_t>(offsetof(CM2SceneExt::FadeState, raw_def));
    constexpr uintptr_t kJmp = raycastModelsHit_site::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(movRegMem(Reg::eCx, Reg::eSi, 0x13C))  // last_hit_doodad_def_
        .step(movMemReg(Reg::eCx, kRawDefSlot, Reg::eAx))
        .build(jmpTo(kJmp));
};

// the collision list walks (doodads, then world objects) skip a model SweepRay::passes on a ray with kPassFadedRay
HOOKKIT_NAMED_BIND_RAW(iterateCollisionList_site, 0x007A279D, {"jmpback", 0x007A27A5}, {"skip", 0x007A2943}) {
    const uintptr_t verdict = HOOKKIT_LAMBDA_ADDR([](CMapDoodadDef* doodad_def, uint32_t flags) {
        if ((flags & kPassFadedRay) == 0) { return 1; }
        CM2Model* model = doodad_def->model_;
        if (model == nullptr) { return 0; }
        return SweepRay::passes(model) ? 0 : 1;
    });
    constexpr uintptr_t kJmpback = iterateCollisionList_site::target("jmpback");
    constexpr uintptr_t kSkip = iterateCollisionList_site::target("skip");
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eCx)
        .step(movRegMem(Reg::eSi, Reg::eDx, 4))
        .step(pushfdStep())
        .step(pushRegs(Reg::eAx, Reg::eCx, Reg::eDx))
        .step(pushMem(Reg::eBp, 0x0C))
        .step(pushReg(Reg::eSi))
        .build(verdict,
            branchOnResult(jmpTo(kJmpback, cmpMemReg8(Reg::eSi, 0x25, Reg::eBx)), jmpTo(kSkip),
                popRegs(Reg::eAx, Reg::eCx, Reg::eDx), popfdStep()),
            8);
};

HOOKKIT_NAMED_BIND_RAW(iterateWorldObjCollisionList_site, 0x007A2A1C, {"jmpback", 0x007A2A23}, {"skip", 0x007A2A8A}) {
    const uintptr_t verdict = HOOKKIT_LAMBDA_ADDR([](CM2Model* model, uint32_t flags) {
        if ((flags & kPassFadedRay) == 0) { return 1; }
        return SweepRay::passes(model) ? 0 : 1;
    });
    constexpr uintptr_t kJmpback = iterateWorldObjCollisionList_site::target("jmpback");
    constexpr uintptr_t kSkip = iterateWorldObjCollisionList_site::target("skip");
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eCx)
        .step(pushMem(Reg::eBp, 0x0C))
        .step(pushReg(Reg::eAx))
        .build(verdict,
            branchOnResult(
                jmpTo(kJmpback, movRegMem(Reg::eAx, Reg::eBp, -0x68), cmpMemImm(Reg::eAx, 0x2D8, 0)), jmpTo(kSkip)));
};
}  // namespace

bool enabled() { return intersect_call_hook::attached.load(); }

void initialize(hookkit::HookTransaction& tx) {
    auto& cvars = *extensions::console::kCvarRegistry;
    if (CM2Scene* scene = CM2Scene::get()) { CM2SceneExt::of(scene)->fadeCreate(); }

    cvars.add<float>({.name = "cameraIndirectAlpha", .init = 0.6f, .min{0.6f}, .max{1.0f}});
    cvars.add<int>({
        .name = "cameraIndirectVisibility",
        .init = 0,
        .min{0},
        .max{1},
        .on_change = [](int on) {
            if ((on != 0) == enabled()) { return; }
            const LONG status = on != 0 ? hookkit::HookTransaction::attachNow(intersect_call{},
                                              iterateCollisionList_site{}, iterateWorldObjCollisionList_site{})
                                        : hookkit::HookTransaction::detachNow(intersect_call{},
                                              iterateCollisionList_site{}, iterateWorldObjCollisionList_site{});
            if (status != NO_ERROR || on != 0) { return; }
            if (CM2Scene* scene = CM2Scene::get()) { CM2SceneExt::of(scene)->fade().clear(); }
        }
    });

    tx.attach(CM2Model::ctor_hook{}, CM2Model::dtor_hook{}, CM2Scene::ctor_hook{}, CM2Scene::dtor_hook{},
        raycastModelsHit_site{}, CMap::setHitTestDebug_hook{});
}
}  // namespace camera::indirect
