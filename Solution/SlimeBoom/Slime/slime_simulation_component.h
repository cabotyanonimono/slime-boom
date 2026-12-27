#pragma once
#include "slime_take_damage_event_component.h"
#include "slime_types.h"
#include "../Utils/instance_bounds.h"
#include "Components/component.h"
#include "Components/compute_shader_component.h"
#include "Components/mesh_renderer.h"
#include <CaboRenderingSystem/RHI/gpu_resources.h>

namespace SlimeBoom
{
// スライム1体分のGPU用データ(位置・回転・スケール・速度・角速度・HP・被ダメージ色のタイマー・種類)。
// Resources/slime.hlsli の SlimeData と同じ並び・大きさにすること(StructuredBufferのstrideになる)。
struct SlimeData
{
    Vector3 position;
    Vector3 rotation;
    Vector3 scale;
    Vector3 velocity;
    Vector3 angular_velocity;
    uint32_t hp;
    float damage_color_timer;
    int32_t slime_type;
};
static_assert(sizeof(SlimeData) == 72, "SlimeData must match SlimeData in slime.hlsli");

// 全スライムのシミュレーションを、GPU(ComputeShader)で行うComponent。
// スライムの生成・物理・最寄りのスライムの検索・プレイヤーの攻撃判定を担当する。
class SlimeSimulationComponent : public engine::Component
{
    static constexpr int kMaxSlimesCount = 8096;
    int m_current_slime_count_ = 512;
    CRS::Buffer m_slime_buffer_;
    engine::AssetPtr<engine::ComputeShaderComponent> m_slime_generator_compute_;
    engine::AssetPtr<engine::ComputeShaderComponent> m_slime_physics_compute_;
    engine::AssetPtr<engine::ComputeShaderComponent> m_closest_slime_compute_;
    engine::AssetPtr<engine::ComputeShaderComponent> m_player_attack_compute_;
    engine::AssetPtr<engine::MeshRenderer> m_slime_renderer_;
    engine::AssetPtr<SlimeTakeDamageEventComponent> m_slime_take_damage_event_component_;

    std::vector<SlimeTypeDefinition> m_slime_types_ = SlimeTypes::CreateDefaultDefinitions();
    CRS::Buffer m_slime_type_params_buffer_;
    CRS::Buffer m_slime_spawn_rates_buffer_;
    // 画面や影に映るスライムだけを描くための球
    std::unique_ptr<InstanceBounds> m_slime_bounds_;
    std::array<float, SlimeTypes::kMaxCount> m_spawn_rates_{};

    /// Slime Rendererが設定されていれば、描画するインスタンスの数を今のスライムの数に合わせる。
    void SyncRendererInstanceCount() const;
    /// 種類の表をGPUのバッファに送り、全シェーダーから slime_type_params として読めるようにする。
    void UploadSlimeTypes();
    /// 出現率をGPUのバッファに送る。
    void UploadSpawnRates();
    /// 種類の表をインスペクターに表示する。変更があればtrueを返す。
    bool DrawSlimeTypesGui();

public:
    void OnStart() override;
    void OnInspectorGui() override;
    void OnUpdate() override;
    void OnDestroy() override;

    static int GetMaxSlimeCount();
    /// 現在のスライムの数を返す。
    int GetCurrentSlimesCount() const;
    /// スライムの数を設定する。最大数を超える場合は最大数に制限され、ComputeShaderのスレッドグループ数と描画のインスタンス数にも反映される。
    void SetCurrentSlimesCount(int count);
    /// スライムの種類ごとの出現率を設定する。種類の数より多い分は無視し、足りない分は0にする。
    /// @param rates 種類の表の並び順ごとの出現率
    void SetSpawnRate(const std::vector<float> &rates);

    /// 種類の数を返す。
    [[nodiscard]] int GetSlimeTypeCount() const;
    /// 種類の名前を返す。範囲外なら空文字を返す。
    [[nodiscard]] std::string GetSlimeTypeName(int type) const;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this)
        );

        if (version >= 3)
        {
            ar(
                CEREAL_NVP(m_slime_generator_compute_),
                CEREAL_NVP(m_slime_physics_compute_),
                CEREAL_NVP(m_closest_slime_compute_),
                CEREAL_NVP(m_player_attack_compute_)
            );
        }

        if (version >= 4)
        {
            ar(
                CEREAL_NVP(m_slime_renderer_)
            );
        }

        if (version >= 5)
        {
            ar(
                CEREAL_NVP(m_slime_take_damage_event_component_)
            );
        }

        if (version >= 6)
        {
            ar(
                CEREAL_NVP(m_slime_types_)
            );
        }
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::SlimeSimulationComponent, 6)