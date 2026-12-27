#pragma once
#include "../compute_result.h"
#include "../Utils/instance_bounds.h"
#include "Components/component.h"
#include <CaboRenderingSystem/RHI/gpu_resources.h>

namespace SlimeBoom
{
// 経験値オーブのシミュレーション用バッファをGPUに用意し、獲得数をCPU側から参照できるようにするComponent。
class ExpSimulationComponent : public engine::Component
{
    static constexpr size_t kMaxExpBufferSize = 262144;

    engine::AssetPtr<ComputeResult> m_compute_result_;
    engine::AssetPtr<engine::ComputeShaderComponent> m_exp_update_;
    CRS::Buffer m_exp_buffer_;
    CRS::Buffer m_exp_count_buffer_;
    // 画面や影に映る経験値だけを描くための球
    std::unique_ptr<InstanceBounds> m_exp_bounds_;
    float m_acquisition_range_ = 10.0f;

    // CollectAllの、回収を始めるまでの時間と回収する残り時間(秒)
    float m_collect_delay_ = 0.0f;
    float m_collect_timer_ = 0.0f;

    // 次のシミュレーションで出現させる経験値オーブ
    Vector3 m_spawn_position_;
    float m_spawn_radius_ = 0.0f;
    int m_spawn_count_ = 0;

    int m_exp_count_ = 0;
    int m_delta_exp_count_ = 0;

    /// 一時的な回収範囲の拡大と、オーブの出現をシェーダーのグローバル値に反映する。
    void UpdateGlobals();

public:
    /// 経験値用のGPUバッファを作成し、シェーダーから参照できるグローバルバッファとして登録する。
    void OnStart() override;
    void OnInspectorGui() override;
    void OnDestroy() override;
    /// ComputeResultの経験値獲得数から、前フレームからの増加数を計算する。
    void OnUpdate() override;

    /// 前フレームからの経験値の獲得数(増加分)を返す。
    int GetDeltaExpCount() const;
    /// 経験値の累計獲得数を返す。
    int GetExpCount() const;
    /// 経験値オーブを獲得できる範囲を返す。
    float GetAcquisitionRange() const;

    /// 経験値オーブを獲得できる範囲を設定する。シェーダーのグローバル値(AcquisitionRange)にも反映される。
    void SetAcquisitionRange(float range);
    /// マップ全体の経験値オーブを、一定時間プレイヤーに引き寄せる。獲得範囲の設定値は変わらない。
    /// @param delay 引き寄せ始めるまでの時間(秒)
    /// @param duration 引き寄せる時間(秒)
    void CollectAll(float delay, float duration);
    /// 経験値オーブを出現させる。オーブの空きが足りない分は出ない。
    /// @param position 中心の位置(地表)
    /// @param radius ばらまく半径
    /// @param count 個数
    void SpawnExp(const Vector3& position, float radius, int count);

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this)
        );

        if (version >= 2)
        {
            ar(
                CEREAL_NVP(m_acquisition_range_)
            );
        }

        if (version >= 3)
        {
            ar(
                CEREAL_NVP(m_compute_result_)
            );
        }

        if (version >= 4)
        {
            ar(
                CEREAL_NVP(m_exp_update_)
            );
        }
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::ExpSimulationComponent, 4)