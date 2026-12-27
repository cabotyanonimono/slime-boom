#include "pch.h"
#include "instance_bounds.h"

#include "game_object.h"
#include "gpu_buffer.h"
#include "logger.h"
#include "Asset/asset_database.h"
#include "Rendering/crs_bridge.h"

namespace SlimeBoom
{
namespace
{
/// 原点から、一番遠い頂点までの距離を返す。
float CalcMeshRadius(const std::vector<Vector3> &vertices)
{
    float max_length_squared = 0.0f;
    for (const auto &vertex : vertices)
        max_length_squared = std::max(max_length_squared, vertex.LengthSquared());
    return std::sqrt(max_length_squared);
}

/// 行列の拡大率を、XYZで一番大きいもので返す。
float CalcMaxScale(const Matrix &world)
{
    return std::sqrt(std::max({
        Vector3(world._11, world._12, world._13).LengthSquared(),
        Vector3(world._21, world._22, world._23).LengthSquared(),
        Vector3(world._31, world._32, world._33).LengthSquared()
    }));
}
}

InstanceBounds::InstanceBounds(const engine::AssetPtr<engine::MeshRenderer> &renderer, const std::string &shader_path,
                               const uint32_t max_count) :
    m_renderer_(renderer),
    m_material_(engine::AssetDatabase::GetAsset<engine::ComputeShader>(shader_path)),
    m_max_count_(max_count)
{
    const auto mesh_renderer = m_renderer_.CastedLock();
    const auto mesh = mesh_renderer != nullptr ? mesh_renderer->GetSharedMesh().CastedLock() : nullptr;
    if (mesh == nullptr || !m_material_.IsValid())
    {
        engine::Logger::Error<InstanceBounds>("GPU culling is disabled. The renderer, mesh or shader is missing: %s",
                                              shader_path.c_str());
        return;
    }

    m_bounds_buffer_ = GpuBuffer::CreateReadWriteStructured(sizeof(Vector4), m_max_count_, "instance_bounds");
    m_material_.SetBuffer("instance_bounds", m_bounds_buffer_.GetHandle());
    m_material_.SetFloat("mesh_radius", CalcMeshRadius(mesh->vertices));
    mesh_renderer->SetInstanceBounds(m_bounds_buffer_.GetHandle());
    m_before_render_token_ = engine::CrsBridge::on_before_render.AddListener([this] { Execute(); });
}

InstanceBounds::~InstanceBounds()
{
    if (m_before_render_token_ == 0)
        return;

    engine::CrsBridge::on_before_render.RemoveListener(m_before_render_token_);
    if (const auto mesh_renderer = m_renderer_.CastedLock())
        mesh_renderer->SetInstanceBounds({});
}

void InstanceBounds::Execute()
{
    const auto mesh_renderer = m_renderer_.CastedLock();
    if (mesh_renderer == nullptr)
        return;

    const auto world = mesh_renderer->GameObject()->Transform()->WorldMatrix();
    const auto count = std::min(mesh_renderer->GetInstanceCount(), m_max_count_);
    m_material_.SetMatrix("renderer_world", world);
    m_material_.SetFloat("renderer_scale", CalcMaxScale(world));
    m_material_.SetUInt("bounds_count", count);
    m_material_.DispatchThreads(count);
}
}
