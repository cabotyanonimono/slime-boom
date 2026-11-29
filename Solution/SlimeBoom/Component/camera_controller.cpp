#include "pch.h"
#include "camera_controller.h"

#include "application.h"
#include "engine_time.h"
#include "gui.h"
#include "input.h"

namespace SlimeBoom
{
void CameraController::OnInspectorGui()
{
    engine::Gui::PropertyField("Sensitivity", m_sensitivity);
    engine::Gui::PropertyField("Target", m_target_);
    engine::Gui::PropertyField("Camera Transform", m_camera_transform_);
    engine::Gui::PropertyField("Map Size", m_map_size_);
    engine::Gui::PropertyField("Camera Position Offset", m_camera_position_offset_);
    engine::Gui::PropertyField("Terrain", m_terrain_);
    engine::Gui::PropertyField("Min Pitch", m_min_pitch_);
    engine::Gui::PropertyField("Max Pitch", m_max_pitch_);
    engine::Gui::PropertyField("Ground Margin", m_ground_margin_);
    engine::Gui::PropertyField("Return Speed", m_return_speed_);
}

float CameraController::ComputeArmRatio(const Vector3& pivot, const Vector3& desired) const
{
    if (m_terrain_ == nullptr)
        return 1.0f;

    const float length = (desired - pivot).Length();
    const float step = std::max(m_terrain_->GetCellSize() * 0.25f, 0.01f);
    const int count = std::max(8, static_cast<int>(std::ceil(length / step)));

    float safe = 0.0f;
    for (int i = 1; i <= count; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(count);
        const Vector3 p = Vector3::Lerp(pivot, desired, t);
        if (p.y < m_terrain_->SampleWorldHeight(p.x, p.z) + m_ground_margin_)
            return safe;
        safe = t;
    }
    return 1.0f;
}

void CameraController::OnUpdate()
{
    if (const auto target = m_target_.CastedLock(); target == nullptr)
        return;

    auto mouse_delta = engine::Input::MouseDelta();
    mouse_delta.x /= engine::Application::WindowWidth();
    mouse_delta.y /= engine::Application::WindowHeight();

    mouse_delta *= m_sensitivity;
    m_yaw_ -= mouse_delta.x * engine::Time::GetDeltaTime();
    m_pitch_ -= mouse_delta.y * engine::Time::GetDeltaTime();
    
    m_pitch_ = std::clamp(m_pitch_, m_min_pitch_, m_max_pitch_);

    auto position_rotation = Quaternion::CreateFromYawPitchRoll(m_yaw_, m_pitch_, 0.0f);
    GameObject()->Transform()->SetLocalRotation(position_rotation);

    m_camera_transform_->SetLocalPosition(m_camera_position_offset_);

    const Vector3 pivot = GameObject()->Transform()->Position();
    const float target_ratio = ComputeArmRatio(pivot, m_camera_transform_->Position());
    if (target_ratio < m_arm_ratio_)
        m_arm_ratio_ = target_ratio;
    else
        m_arm_ratio_ = (std::min)(target_ratio, m_arm_ratio_ + m_return_speed_ * engine::Time::GetDeltaTime());
    m_camera_transform_->SetLocalPosition(m_camera_position_offset_ * m_arm_ratio_);

    auto min = m_map_size_->GetMin();
    auto max = m_map_size_->GetMax();
    auto camera_pos = m_camera_transform_->Position();

    camera_pos.x = std::clamp(camera_pos.x, min.x, max.x);
    camera_pos.y = std::clamp(camera_pos.y, min.y, max.y);
    camera_pos.z = std::clamp(camera_pos.z, min.z, max.z);

    if (const auto terrain = m_terrain_.CastedLock(); terrain != nullptr)
        camera_pos.y = (std::max)(camera_pos.y, terrain->SampleWorldHeight(camera_pos.x, camera_pos.z) + m_ground_margin_);
    m_camera_transform_->SetPosition(camera_pos);
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::CameraController)