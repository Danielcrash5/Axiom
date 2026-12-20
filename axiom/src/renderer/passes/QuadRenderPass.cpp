/**
 * @file axiom/src/renderer/passes/QuadRenderPass.cpp
 * @brief Implements the quad render pass module.
 */

#include <axiom/renderer/passes/QuadRenderPass.h>

#include <axiom/core/Logger.h>
#include <axiom/renderer/Renderer.h>
#include <axiom/renderer/ShaderRegistry.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <vector>

namespace axiom::renderer::passes {
namespace {

/** @brief Stores the data for the quad vertex. */
struct QuadVertex {
    /** @brief Stores the position. */
    float position[4];
    /** @brief Stores the color. */
    float color[4];
    float local[2];
    float thickness;
};

constexpr std::array<glm::vec3, 6> kUnitQuad{{
    {-0.5f, -0.5f, 0.0f},
    { 0.5f, -0.5f, 0.0f},
    { 0.5f,  0.5f, 0.0f},
    { 0.5f,  0.5f, 0.0f},
    {-0.5f,  0.5f, 0.0f},
    {-0.5f, -0.5f, 0.0f},
}};

} // namespace

QuadRenderPass::~QuadRenderPass() {
    if (!m_backend) {
        return;
    }
    if (m_pipeline.valid()) {
        m_backend->destroyPipeline(m_pipeline);
    }
    if (m_circlePipeline.valid()) {
        m_backend->destroyPipeline(m_circlePipeline);
    }
    if (m_vertexBuffer.valid()) {
        m_backend->destroyBuffer(m_vertexBuffer);
    }
}

rhi::RHIResult<void> QuadRenderPass::ensureVertexCapacity(size_t vertexCount) {
    if (vertexCount <= m_vertexCapacity) {
        return {};
    }

    size_t newCapacity = std::max<size_t>(m_vertexCapacity, kUnitQuad.size());
    while (newCapacity < vertexCount) {
        if (newCapacity > std::numeric_limits<size_t>::max() / 2) {
            return std::unexpected(rhi::RHIError::outOfMemory);
        }
        newCapacity *= 2;
    }
    if (newCapacity > std::numeric_limits<uint64_t>::max() /
                          sizeof(QuadVertex)) {
        return std::unexpected(rhi::RHIError::outOfMemory);
    }

    auto buffer = m_backend->createBuffer({
        .sizeBytes = newCapacity * sizeof(QuadVertex),
        .usage = rhi::BufferUsage::vertex | rhi::BufferUsage::copyDst,
        .debugName = "SceneQuadVertices",
    });
    if (!buffer) {
        return std::unexpected(buffer.error());
    }

    const rhi::BufferHandle previousBuffer = m_vertexBuffer;
    m_vertexBuffer = *buffer;
    m_vertexCapacity = newCapacity;
    if (previousBuffer.valid()) {
        m_backend->destroyBuffer(previousBuffer);
    }
    return {};
}

rhi::RHIResult<void> QuadRenderPass::initialize(
    Renderer& renderer, rhi::SurfaceHandle surface,
    rhi::TextureFormat colorTargetFormat) {
    if (m_backend || !renderer.initialized() || !surface.valid()) {
        return std::unexpected(rhi::RHIError::invalidDescriptor);
    }

    m_backend = &renderer.backend();
    m_surface = surface;

    if (auto result = ensureVertexCapacity(kUnitQuad.size()); !result) {
        return std::unexpected(result.error());
    }

    rhi::VertexLayout vertexLayout{
        .stride = sizeof(QuadVertex),
        .attributes = {
            {.semantic = "POSITION", .location = 0,
             .format = rhi::VertexFormat::float32x4,
             .offset = offsetof(QuadVertex, position)},
            {.semantic = "COLOR", .location = 1,
             .format = rhi::VertexFormat::float32x4,
             .offset = offsetof(QuadVertex, color)},
        },
    };

    auto shaderId = renderer.shaderRegistry().compileFromSource(
        "engine://shaders/Renderer2D/Quad.slang",
        vertexLayout);
    if (!shaderId) {
        return std::unexpected(shaderId.error());
    }

    const rhi::ShaderDesc* shader = renderer.shaderRegistry().find(*shaderId);
    if (!shader) {
        AXIOM_ERROR("QuadRenderPass: kompilierter Shader fehlt im ShaderRegistry");
        return std::unexpected(rhi::RHIError::invalidDescriptor);
    }

    rhi::PipelineDesc pipelineDesc{
        .shader = *shader,
        .state = {
            .blend = rhi::BlendMode::alphaBlend,
            .depthTest = false,
            .depthWrite = false,
            .cull = rhi::CullMode::none,
            .topology = rhi::PrimitiveTopology::triangleList,
        },
        .colorTargetFormat = colorTargetFormat,
    };
    auto pipeline = m_backend->createPipeline(pipelineDesc);
    if (!pipeline) {
        return std::unexpected(pipeline.error());
    }
    m_pipeline = *pipeline;
    vertexLayout.attributes.push_back({.semantic = "TEXCOORD0", .location = 2,
        .format = rhi::VertexFormat::float32x2, .offset = offsetof(QuadVertex, local)});
    vertexLayout.attributes.push_back({.semantic = "TEXCOORD1", .location = 3,
        .format = rhi::VertexFormat::float32, .offset = offsetof(QuadVertex, thickness)});
    auto circleId = renderer.shaderRegistry().compileFromSource(
        "engine://shaders/Renderer2D/Circle.slang", std::move(vertexLayout));
    if (!circleId) return std::unexpected(circleId.error());
    const auto* circleShader = renderer.shaderRegistry().find(*circleId);
    if (!circleShader) return std::unexpected(rhi::RHIError::invalidDescriptor);
    pipelineDesc.shader = *circleShader;
    auto circlePipeline = m_backend->createPipeline(pipelineDesc);
    if (!circlePipeline) return std::unexpected(circlePipeline.error());
    m_circlePipeline = *circlePipeline;
    return {};
}

void QuadRenderPass::setup(rendergraph::RenderGraphBuilder& builder) {
    m_target = {};
    const View* view = builder.currentView();
    const auto presentTarget = builder.presentTargetResource();
    if (!view || !presentTarget.valid() ||
        view->target.kind != RenderTargetKind::swapchain ||
        !(view->target.surface == m_surface)) {
        return;
    }

    m_target = builder.write(presentTarget, rhi::TextureLayout::colorAttachment);
}

void QuadRenderPass::execute(rendergraph::RenderContext& ctx,
                             rhi::CommandList& cmd) {
    if (!m_target.valid() || !m_pipeline.valid() || !m_vertexBuffer.valid()) {
        return;
    }

    const auto items = ctx.items();
    std::vector<QuadVertex> vertices;
    struct DrawRange {
        rhi::PipelineHandle pipeline;
        rhi::BindGroupHandle group;
        size_t first;
        size_t count;
    };
    std::vector<DrawRange> ranges;
    vertices.reserve(items.size() * kUnitQuad.size());
    const View *view = ctx.currentView();
    const glm::mat4 viewProjection =
        view ? view->projectionMatrix * view->viewMatrix : glm::mat4(1.0f);

    auto appendVertex = [&](const RenderItem& item, const glm::mat4& transform,
                            const glm::vec3& position) {
        const glm::vec4 clip = transform * glm::vec4(position, 1.0f);
        if (std::abs(clip.w) <= 1.0e-6f) return false;
        const glm::vec3 ndc = glm::vec3(clip) / clip.w;
        vertices.push_back({{ndc.x, ndc.y, ndc.z, 1.0f},
                            {item.color.r, item.color.g, item.color.b, item.color.a},
                            {position.x * 2.0f, position.y * 2.0f}, item.thickness});
        return true;
    };

    for (const RenderItem &item : items) {
        const glm::mat4 transform = viewProjection * item.transform;
        const size_t start = vertices.size();
        bool valid = true;
        if (item.primitive == RenderPrimitive::quad || item.primitive == RenderPrimitive::line) {
            for (const auto& position : kUnitQuad) {
                if (!appendVertex(item, transform, position)) { valid = false; break; }
            }
        } else if (item.primitive == RenderPrimitive::circle && item.thickness > 0.0f) {
            for (const auto& position : kUnitQuad) {
                if (!appendVertex(item, transform, position)) { valid = false; break; }
            }
        }
        if (!valid) vertices.resize(start);
        if (vertices.size() > start) {
            const auto pipeline = item.primitive == RenderPrimitive::circle ? m_circlePipeline
                                    : item.material && item.material->isBuilt()
                                      ? item.material->pipelineHandle() : m_pipeline;
            const auto group = item.primitive != RenderPrimitive::circle && item.material && item.material->isBuilt()
                                   ? item.material->bindGroupHandle() : rhi::BindGroupHandle{};
            if (!ranges.empty() && ranges.back().pipeline == pipeline && ranges.back().group == group) {
                ranges.back().count += vertices.size() - start;
            } else {
                ranges.push_back({pipeline, group, start, vertices.size() - start});
            }
        }
    }

    if (vertices.size() > std::numeric_limits<uint32_t>::max()) {
        AXIOM_ERROR("QuadRenderPass: Zu viele Quad-Vertices fuer einen Draw-Aufruf");
        vertices.clear();
    }

    if (!vertices.empty()) {
        if (auto result = ensureVertexCapacity(vertices.size()); !result) {
            AXIOM_ERROR("QuadRenderPass: Vertex-Buffer konnte nicht erweitert werden");
            vertices.clear();
        } else if (auto result = m_backend->uploadBufferData(
                       m_vertexBuffer, 0, std::as_bytes(std::span{vertices}));
                   !result) {
            AXIOM_ERROR("QuadRenderPass: Scene-Vertices konnten nicht hochgeladen werden");
            vertices.clear();
        }
    }

    std::optional<rhi::ClearColor> clear;
    if (ctx.isFirstWrite(m_target)) {
        clear = rhi::ClearColor{0.05f, 0.05f, 0.08f, 1.0f};
    }

    cmd.beginRendering(ctx.resolveTexture(m_target), std::nullopt, clear);
    if (!vertices.empty()) {
        cmd.bindVertexBuffer(0, m_vertexBuffer);
        for (const auto& range : ranges) {
            cmd.bindPipeline(range.pipeline);
            if (range.group.valid()) cmd.bindGroup(0, range.group);
            cmd.draw(static_cast<uint32_t>(range.count), 1, static_cast<uint32_t>(range.first), 0);
        }
    }
    cmd.endRendering();
}

} // namespace axiom::renderer::passes
