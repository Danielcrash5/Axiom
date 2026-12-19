#include <axiom/renderer/ShaderCompiler.h>
#include <axiom/assets/VFS.h>

#include <slang.h>
#include <slang-com-ptr.h>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <limits>
#include <optional>
#include <string_view>

namespace axiom::renderer {
namespace {

using Slang::ComPtr;

std::string diagnosticsText(slang::IBlob* blob) {
    if (!blob) return {};
    return {static_cast<const char*>(blob->getBufferPointer()), blob->getBufferSize()};
}

SlangStage slangStage(ShaderStageKind stage) {
    switch (stage) {
    case ShaderStageKind::vertex: return SLANG_STAGE_VERTEX;
    case ShaderStageKind::fragment: return SLANG_STAGE_FRAGMENT;
    case ShaderStageKind::compute: return SLANG_STAGE_COMPUTE;
    }
    return SLANG_STAGE_NONE;
}

const char* entryPointName(ShaderStageKind stage) {
    switch (stage) {
    case ShaderStageKind::vertex: return "vertexMain";
    case ShaderStageKind::fragment: return "fragmentMain";
    case ShaderStageKind::compute: return "computeMain";
    }
    return "";
}

rhi::ShaderStage rhiStage(ShaderStageKind stage) {
    switch (stage) {
    case ShaderStageKind::vertex: return rhi::ShaderStage::vertex;
    case ShaderStageKind::fragment: return rhi::ShaderStage::pixel;
    case ShaderStageKind::compute: return rhi::ShaderStage::compute;
    }
    return rhi::ShaderStage::none;
}

std::optional<rhi::VertexFormat> vertexFormat(slang::TypeReflection* type) {
    if (type->getScalarType() == slang::TypeReflection::UInt32 &&
        type->getKind() == slang::TypeReflection::Kind::Scalar)
        return rhi::VertexFormat::uint32;
    if (type->getScalarType() != slang::TypeReflection::Float32) return {};
    if (type->getKind() == slang::TypeReflection::Kind::Scalar)
        return rhi::VertexFormat::float32;
    if (type->getKind() != slang::TypeReflection::Kind::Vector) return {};
    switch (type->getColumnCount()) {
    case 2: return rhi::VertexFormat::float32x2;
    case 3: return rhi::VertexFormat::float32x3;
    case 4: return rhi::VertexFormat::float32x4;
    default: return {};
    }
}

bool reflectInput(slang::VariableLayoutReflection* var, size_t parentLocation,
                  std::vector<rhi::VertexAttribute>& inputs, std::string& error) {
    auto* layout = var->getTypeLayout();
    auto* type = layout->getType();
    const auto location = parentLocation + var->getOffset(SLANG_PARAMETER_CATEGORY_VARYING_INPUT);
    if (type->getKind() == slang::TypeReflection::Kind::Struct) {
        for (unsigned i = 0; i < layout->getFieldCount(); ++i)
            if (!reflectInput(layout->getFieldByIndex(i), location, inputs, error)) return false;
        return true;
    }
    const char* semantic = var->getSemanticName();
    if (semantic && std::string_view(semantic).starts_with("SV_")) return true;
    const auto format = vertexFormat(type);
    if (!format || location > std::numeric_limits<uint32_t>::max()) {
        error = "Unsupported vertex input type or location.";
        return false;
    }
    inputs.push_back({semantic ? semantic : (var->getName() ? var->getName() : ""),
                      static_cast<uint32_t>(location), *format, 0});
    return true;
}

bool reflectBindings(slang::ProgramLayout* layout, rhi::ShaderStage stage,
                     std::vector<rhi::ReflectedBinding>& bindings, std::string& error) {
    for (unsigned i = 0; i < layout->getParameterCount(); ++i) {
        auto* var = layout->getParameterByIndex(i);
        auto* type = var->getTypeLayout();
        if (type->getBindingRangeCount() == 0) continue;
        if (type->getBindingRangeCount() != 1) {
            error = "Resource parameter contains multiple binding ranges. Use separate resources.";
            return false;
        }
        rhi::BindingType kind;
        switch (type->getBindingRangeType(0)) {
        case slang::BindingType::ConstantBuffer: kind = rhi::BindingType::uniformBuffer; break;
        case slang::BindingType::RawBuffer:
        case slang::BindingType::MutableRawBuffer: kind = rhi::BindingType::storageBuffer; break;
        case slang::BindingType::Texture: kind = rhi::BindingType::sampledTexture; break;
        case slang::BindingType::Sampler: kind = rhi::BindingType::sampler; break;
        default:
            error = std::string("Unsupported resource binding: ") + (var->getName() ? var->getName() : "");
            return false;
        }
        auto count = type->getBindingRangeBindingCount(0);
        if (count < 1 || static_cast<uint64_t>(count) > UINT32_MAX) {
            error = "Unbounded or unresolved resource arrays are not supported.";
            return false;
        }
        bindings.push_back({var->getName() ? var->getName() : "", var->getBindingSpace(),
                            var->getBindingIndex(), kind, static_cast<uint32_t>(count), stage});
    }
    return true;
}

} // namespace

ShaderCompiler::Result ShaderCompiler::compile(const std::string& source,
                                               const std::string& sourceName,
                                               ShaderStageKind stage) const {
    Result result;
    ComPtr<slang::IGlobalSession> global;
    if (SLANG_FAILED(slang_createGlobalSession(SLANG_API_VERSION, global.writeRef()))) {
        result.errors = "Could not create Slang global session.";
        return result;
    }

    slang::TargetDesc target;
    target.format = SLANG_SPIRV;
    target.profile = global->findProfile("spirv_1_6");
    slang::SessionDesc desc;
    desc.targets = &target;
    desc.targetCount = 1;
    desc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;

    std::string physical = sourceName;
    if (sourceName.find("://") != std::string::npos) {
        auto resolved = VFS::resolvePhysicalPath(sourceName);
        if (!resolved.empty()) physical = resolved;
    }
    const auto parent = std::filesystem::path(physical).parent_path().string();
    const char* searchPath = parent.c_str();
    desc.searchPaths = &searchPath;
    desc.searchPathCount = 1;

    ComPtr<slang::ISession> session;
    if (SLANG_FAILED(global->createSession(desc, session.writeRef()))) {
        result.errors = "Could not create Slang session.";
        return result;
    }
    ComPtr<slang::IBlob> diagnostics;
    auto* module = session->loadModuleFromSourceString("axiom_shader", physical.c_str(),
                                                       source.c_str(), diagnostics.writeRef());
    if (!module) {
        result.errors = diagnosticsText(diagnostics);
        if (result.errors.empty()) result.errors = "Could not load Slang module.";
        return result;
    }
    result.warnings += diagnosticsText(diagnostics);
    diagnostics.setNull();

    ComPtr<slang::IEntryPoint> entry;
    if (SLANG_FAILED(module->findAndCheckEntryPoint(entryPointName(stage), slangStage(stage),
                                                    entry.writeRef(), diagnostics.writeRef()))) {
        result.errors = diagnosticsText(diagnostics);
        if (result.errors.empty()) result.errors = "Could not find the requested shader entry point.";
        return result;
    }
    result.warnings += diagnosticsText(diagnostics);
    diagnostics.setNull();

    slang::IComponentType* components[] = {module, entry};
    ComPtr<slang::IComponentType> composite, linked;
    if (SLANG_FAILED(session->createCompositeComponentType(components, 2, composite.writeRef(),
                                                           diagnostics.writeRef()))) {
        result.errors = diagnosticsText(diagnostics);
        if (result.errors.empty()) result.errors = "Could not compose shader.";
        return result;
    }
    result.warnings += diagnosticsText(diagnostics);
    diagnostics.setNull();
    if (SLANG_FAILED(composite->link(linked.writeRef(), diagnostics.writeRef()))) {
        result.errors = diagnosticsText(diagnostics);
        if (result.errors.empty()) result.errors = "Could not link shader.";
        return result;
    }
    result.warnings += diagnosticsText(diagnostics);
    diagnostics.setNull();

    auto* layout = linked->getLayout(0, diagnostics.writeRef());
    if (!layout) {
        result.errors = diagnosticsText(diagnostics);
        if (result.errors.empty()) result.errors = "Could not reflect shader layout.";
        return result;
    }
    if (!reflectBindings(layout, rhiStage(stage), result.bindings, result.errors)) return result;
    if (stage == ShaderStageKind::vertex) {
        auto* ep = layout->getEntryPointByIndex(0);
        if (!ep) {
            result.errors = "Missing reflected entry point.";
            return result;
        }
        for (unsigned i = 0; i < ep->getParameterCount(); ++i) {
            auto* param = ep->getParameterByIndex(i);
            if (!reflectInput(param, 0, result.inputs, result.errors)) return result;
        }
        std::sort(result.inputs.begin(), result.inputs.end(),
                  [](const auto& a, const auto& b) { return a.location < b.location; });
    }
    diagnostics.setNull();
    ComPtr<slang::IBlob> code;
    if (SLANG_FAILED(linked->getEntryPointCode(0, 0, code.writeRef(), diagnostics.writeRef())) ||
        !code || code->getBufferSize() == 0 || code->getBufferSize() % sizeof(uint32_t) != 0) {
        result.errors = diagnosticsText(diagnostics);
        if (result.errors.empty()) result.errors = "Could not generate SPIR-V.";
        return result;
    }
    result.warnings += diagnosticsText(diagnostics);
    const auto* bytes = static_cast<const uint8_t*>(code->getBufferPointer());
    result.spirv.resize(code->getBufferSize() / sizeof(uint32_t));
    std::memcpy(result.spirv.data(), bytes, code->getBufferSize());
    return result;
}

} // namespace axiom::renderer
