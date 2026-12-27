#pragma once
#include "Asset/asset_ptr.h"
#include "Components/mesh_renderer.h"
#include "Rendering/compute_material.h"
#include <CaboRenderingSystem/RHI/gpu_resources.h>

namespace SlimeBoom
{
// インスタンス描画のGPUカリングに使う包む球を、毎フレームComputeShaderで計算してMeshRendererに渡す。
// 生きている間だけ有効で、破棄するとMeshRendererは全インスタンスを描く状態に戻る。
class InstanceBounds
{
    engine::AssetPtr<engine::MeshRenderer> m_renderer_;
    engine::ComputeMaterial m_material_;
    CRS::Buffer m_bounds_buffer_;
    uint32_t m_max_count_ = 0;
    size_t m_before_render_token_ = 0;

    /// 球を計算するComputeShaderを実行する。
    void Execute();

public:
    /// @param renderer 対象のMeshRenderer
    /// @param shader_path 球を計算するComputeShader(instance_bounds.hlsliを使うもの)のResourcesからのパス。
    /// 使えない場合はカリングせず、全インスタンスを描く
    /// @param max_count インスタンスの最大数
    InstanceBounds(const engine::AssetPtr<engine::MeshRenderer> &renderer, const std::string &shader_path,
                   uint32_t max_count);
    ~InstanceBounds();

    InstanceBounds(const InstanceBounds &) = delete;
    InstanceBounds &operator=(const InstanceBounds &) = delete;
};
}
