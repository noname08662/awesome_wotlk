#include <cstdint>
#include <optional>
#include <span>

#include "CameraActionCamTarget.h"
#include "CameraPort.h"

#include "include/DB/ClientDB.h"
#include "include/DB/DBRecords.h"
#include "include/M2/CM2Model.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/ObjectManager/ObjectManagerEnums.h"

namespace camera {
namespace {
camera_action_cam::ModelBox modelBox(const AaBox& box) {
    return {
        .min_x = box.min.x,
        .min_y = box.min.y,
        .min_z = box.min.z,
        .max_x = box.max.x,
        .max_y = box.max.y,
        .max_z = box.max.z
    };
}

struct GameObjectBoxes {
    std::optional<camera_action_cam::ModelBox> sequence;
    camera_action_cam::ModelBox file;
};

GameObjectBoxes gameObjectBoxes(const M2Data* data) {
    using camera_action_cam::kNoSequence;
    const std::span<const M2Sequence> sequences(data->sequences.data, data->sequences.count);
    const std::span<const uint16_t> hash(data->sequence_idx_hash_by_id.data, data->sequence_idx_hash_by_id.count);
    const auto find = [&](uint32_t id) { return camera_action_cam::findSequenceIndex(id, hash, sequences); };
    const auto has = [&](uint32_t id) { return find(id) != kNoSequence; };
    uint32_t id = camera_action_cam::kAnimHold;
    if (!has(id)) {
        const auto fallback = [](uint32_t from) -> std::optional<uint32_t> {
            const auto* rec = client_db::getRowById<AnimationDataRec>("animationData", from);
            if (rec == nullptr) { return std::nullopt; }
            return rec->fallback;
        };
        id = camera_action_cam::resolveSequenceId(
            camera_action_cam::kAnimStand, has, fallback, sequences.size(), !sequences.empty() ? sequences[0].id : 0u);
    }
    const uint32_t index = id != kNoSequence ? find(id) : kNoSequence;
    GameObjectBoxes boxes{.sequence = std::nullopt, .file = modelBox(data->bounds.extent)};
    if (index != kNoSequence) { boxes.sequence = modelBox(sequences[index].bounds.extent); }
    return boxes;
}

float gameObjectSelectionRadius(CGObject_C* object) {
    const M2Data* data = object->loadedModelData();
    if (data == nullptr) { return 0.0f; }
    const auto [sequence, file] = gameObjectBoxes(data);
    const float footprint = camera_action_cam::footprintSize(true, sequence ? &*sequence : nullptr, file, 0.0f);
    return camera_action_cam::gameObjectSelectionRadius(footprint, object->getTrueScale());
}

float gameObjectHeight(CGObject_C* object) {
    const M2Data* data = object->loadedModelData();
    if (data == nullptr) { return camera_action_cam::kObjectHeightDefault; }
    const auto [sequence, file] = gameObjectBoxes(data);
    return camera_action_cam::sequenceTopZ(true, sequence ? &*sequence : nullptr, file);
}

float corpseSelectionRadius(CGObject_C* object) {
    const M2Data* data = object->loadedModelData();
    if (data == nullptr) { return 0.0f; }
    std::optional<camera_action_cam::ModelBox> geo_box;
    const uint32_t display_id = object->getValue<uint32_t>(eCorpseFieldDisplayId);
    if (const auto* display = client_db::getRowById<CreatureDisplayInfoRec>("creatureDisplayInfo", display_id)) {
        if (const auto* model = client_db::getRowById<CreatureModelDataRec>("creatureModelData", display->model_id)) {
            geo_box = camera_action_cam::ModelBox{model->geo_box_min_x, model->geo_box_min_y, model->geo_box_min_z,
                model->geo_box_max_x, model->geo_box_max_y, model->geo_box_max_z};
        }
    }
    return camera_action_cam::corpseSelectionRadius(
        data->bounds.radius, object->getTrueScale(), geo_box ? &*geo_box : nullptr);
}
}  // namespace

float targetSelectionRadius(CGObject_C* target) {
    if (CGUnit_C* unit = target->as<CGUnit_C, eTypemaskUnit>()) { return unit->selectionRadius(); }
    const uint32_t type = target->entry_->type;
    if ((type & eTypemaskGameobject) != 0) { return gameObjectSelectionRadius(target); }
    if ((type & eTypemaskCorpse) != 0) { return corpseSelectionRadius(target); }
    return 0.0f;
}

float focusHeight(CGObject_C* object) {
    if (object->as<CGUnit_C, eTypemaskUnit>() != nullptr) { return object->getTrueScale() * object->height_; }
    if ((object->entry_->type & eTypemaskGameobject) != 0) { return object->scale_ * gameObjectHeight(object); }
    return object->scale_ * camera_action_cam::kObjectHeightDefault;
}

float zoomKnee(const CGCamera* camera) {
    auto* target = object_mgr::get<CGObject_C>(camera->target_guid_, eTypemaskObject);
    if (target == nullptr) { return 1.5f; }
    return camera_action_cam::zoomKnee(targetSelectionRadius(target));
}
}  // namespace camera
