#pragma once

#include <hookkit/accessor.h>
#include <hookkit/transaction.h>

#include <array>
#include <cstdint>

#include "CameraActionCam.h"
#include "Extensions.h"

#include "include/Camera/CGCamera.h"
#include "include/Lib/Lua.h"
#include "include/Math/Primitives.h"
#include "include/ObjectManager/CGObject_C.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/ObjectManager/ObjectManager.h"
#include "include/ObjectManager/ObjectManagerEnums.h"

namespace camera {
inline constexpr utils::Accessor<camera_action_cam::States, struct StatesTag> kStates;

inline CGUnit_C* targetUnit(const CGCamera* camera) {
    return object_mgr::get<CGUnit_C>(camera->target_guid_, eTypemaskUnit);
}

inline Vec3f toVec(const std::array<float, 3>& a) { return {a[0], a[1], a[2]}; }

// CameraTarget.cpp
float targetSelectionRadius(CGObject_C* target);
float focusHeight(CGObject_C* object);
float zoomKnee(const CGCamera* camera);

// CameraZoom.cpp
void smoothTarget(CGCamera* camera, CGObject_C* target, uint32_t time, camera_action_cam::CameraState& state);
void initializeZoom(hookkit::HookTransaction& tx);

// CameraSmoothing.cpp
void updateHeadMovement(CGCamera* camera, CGUnit_C* unit, camera_action_cam::HeadMovement& head);
void initializeSmoothing(hookkit::HookTransaction& tx);

// CameraCollision.cpp
void initializeCollision(hookkit::HookTransaction& tx);

// CameraPitch.cpp
void initializePitch(hookkit::HookTransaction& tx);
}  // namespace camera
