#pragma once
#include "map_size_component.h"
#include "terrain_grid_component.h"
#include "Asset/asset_ptr.h"
#include "Components/camera_component.h"
#include "Components/component.h"

namespace SlimeBoom
{
// マウス移動でターゲットの周囲を回るようにカメラを回転させるComponent。
// カメラの位置はMapSizeComponentの範囲内に制限される。
class CameraController : public engine::Component
{
    float m_yaw_;
    float m_pitch_;
    float m_sensitivity = 2.0f;
    Vector3 m_camera_position_offset_;
    engine::AssetPtr<engine::Transform> m_target_;
    engine::AssetPtr<engine::Transform> m_camera_transform_;
    engine::AssetPtr<MapSizeComponent> m_map_size_;
    engine::AssetPtr<TerrainGridComponent> m_terrain_;
    //pitchの範囲(ラジアン)。
    float m_min_pitch_ = -1.2f;
    float m_max_pitch_ = 1.2f;
    
    float m_ground_margin_ = 1.0f;
    float m_return_speed_ = 3.0f;
    float m_arm_ratio_ = 1.0f;

    float ComputeArmRatio(const Vector3& pivot, const Vector3& desired) const;

public:
    void OnInspectorGui() override;
    /// マウスの移動量からyaw/pitchを更新して回転させ、カメラ位置をマップの範囲内に収める。
    void OnUpdate() override;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_sensitivity),
            CEREAL_NVP(m_target_)
        );

        if (version >= 3)
        {
            ar(
                CEREAL_NVP(m_camera_transform_),
                CEREAL_NVP(m_map_size_)
            );
        }

        if (version >= 4)
        {
            ar(
                CEREAL_NVP(m_camera_position_offset_)
            );
        }

        if (version >= 5)
        {
            ar(
                CEREAL_NVP(m_terrain_),
                CEREAL_NVP(m_min_pitch_),
                CEREAL_NVP(m_max_pitch_),
                CEREAL_NVP(m_ground_margin_),
                CEREAL_NVP(m_return_speed_)
            );
        }
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::CameraController, 5)
