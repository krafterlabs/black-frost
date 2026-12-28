#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <glm/glm.hpp>
#include <webgpu/webgpu_cpp.h>

#include "procedural/terrain.hpp"

namespace render {

struct Camera {
    glm::vec3 position{};
    glm::vec3 target{};
    float aspect = 16.0f / 9.0f;
};

constexpr int kFieldSize = 1024;       // heightfield texels per side for the path tracer
constexpr float kFieldExtent = 336.0f;  // and the world half-width it covers

struct Options {
    std::uint32_t particles = 16384;
    std::uint32_t shadowSize = 2048;
    bool liveShadows = false;
    std::uint32_t traceSize = 1280;  // longest side of the ray and path traced image
};

struct Stats {
    int drawnChunks = 0;
    std::uint32_t triangles = 0;
    std::uint32_t samples = 0;  // path tracer only
};

class Renderer {
public:
    Renderer(wgpu::Device device, wgpu::TextureFormat surfaceFormat, const Options& options);

    void uploadWorld(const std::vector<procedural::Chunk>& chunks, const procedural::MeshData& tree);
    // Moving spheres for this frame: xyz centre, w radius.
    void setBalls(const std::vector<glm::vec4>& balls);
    void uploadHeightfield(const std::vector<float>& heights);
    // Recreates the screen-sized targets. Output size is the surface, scale the internal resolution.
    void resize(std::uint32_t width, std::uint32_t height, float scale);
    Stats draw(const wgpu::TextureView& output, const Camera& camera, float time, float delta);
    // Ray traced: one clean image per frame. Path traced: one more noisy sample, restarted when the camera moves.
    Stats trace(const wgpu::TextureView& output, const Camera& camera, bool path);

private:
    static constexpr int kBloomLevels = 5;

    struct GpuChunk {
        wgpu::Buffer vertices;
        wgpu::Buffer props;
        std::uint32_t propCount = 0;
        glm::vec3 minimum{};
        glm::vec3 maximum{};
    };

    void createPipelines(wgpu::TextureFormat surfaceFormat);
    void drawWorld(wgpu::RenderPassEncoder& pass, const glm::mat4& viewProj, Stats& stats) const;
    void createSphere(int rings, int segments);
    void drawBalls(wgpu::RenderPassEncoder& pass, Stats& stats) const;
    void fullscreen(wgpu::CommandEncoder& encoder, const wgpu::TextureView& target,
                    const wgpu::RenderPipeline& pipeline, const wgpu::BindGroup& group, bool additive) const;
    [[nodiscard]] wgpu::Buffer buffer(const void* data, std::size_t size, wgpu::BufferUsage usage) const;

    wgpu::Device m_device;
    wgpu::Queue m_queue;
    wgpu::Sampler m_sampler;

    std::vector<GpuChunk> m_chunks;
    wgpu::Buffer m_terrainIndices;
    std::uint32_t m_terrainIndexCount = 0;
    wgpu::Buffer m_treeVertices;
    wgpu::Buffer m_treeIndices;
    std::uint32_t m_treeIndexCount = 0;
    wgpu::Buffer m_identity;

    wgpu::Buffer m_frameUniforms;
    wgpu::Buffer m_particleUniforms;
    wgpu::Buffer m_postUniforms;
    wgpu::Buffer m_bloomUniforms;
    wgpu::Buffer m_particles;
    Options m_options;

    wgpu::RenderPipeline m_ballPipeline;
    wgpu::BindGroup m_ballGroup;
    wgpu::Buffer m_ballVertices;
    wgpu::Buffer m_ballIndices;
    wgpu::Buffer m_balls;
    std::uint32_t m_ballIndexCount = 0;
    std::uint32_t m_ballCount = 0;
    std::uint32_t m_ballCapacity = 0;

    wgpu::Texture m_field;
    wgpu::Buffer m_traceUniforms;
    wgpu::Buffer m_accumulation;
    wgpu::ComputePipeline m_tracePipeline;
    wgpu::RenderPipeline m_presentPipeline;
    wgpu::BindGroup m_traceGroup;
    wgpu::BindGroup m_presentGroup;
    glm::mat4 m_traceViewProj{0.0f};
    std::uint32_t m_traceWidth = 0;
    std::uint32_t m_traceHeight = 0;
    std::uint32_t m_samples = 0;
    float m_traceScale = 1.0f;

    wgpu::RenderPipeline m_shadowPipeline;
    wgpu::RenderPipeline m_scenePipeline;
    wgpu::RenderPipeline m_skyPipeline;
    wgpu::ComputePipeline m_simulatePipeline;
    wgpu::RenderPipeline m_particlePipeline;
    wgpu::RenderPipeline m_brightPipeline;
    wgpu::RenderPipeline m_downPipeline;
    wgpu::RenderPipeline m_upPipeline;
    wgpu::RenderPipeline m_compositePipeline;

    wgpu::BindGroup m_shadowGroup;
    wgpu::BindGroup m_sceneGroup;
    wgpu::BindGroup m_skyGroup;
    wgpu::BindGroup m_simulateGroup;
    wgpu::BindGroup m_particleGroup;
    wgpu::BindGroup m_brightGroup;
    std::array<wgpu::BindGroup, kBloomLevels - 1> m_downGroups;
    std::array<wgpu::BindGroup, kBloomLevels - 1> m_upGroups;
    wgpu::BindGroup m_compositeGroup;

    glm::mat4 m_shadowViewProj{0.0f};  // what the shadow map was last drawn with
    wgpu::TextureView m_shadowColor;
    wgpu::TextureView m_shadowDepth;
    wgpu::TextureView m_sceneMultisampled;
    wgpu::TextureView m_sceneDepth;
    wgpu::TextureView m_sceneResolved;
    std::array<wgpu::TextureView, kBloomLevels> m_bloom;
};

}  // namespace render
