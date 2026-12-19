/**
 * @file axiom/src/renderer/ShaderRegistry.cpp
 * @brief Implements the shader registry module.
 */

#include <axiom/renderer/ShaderRegistry.h>
#include <axiom/assets/VFS.h>
#include <axiom/core/Logger.h>
#include <algorithm>
#include <cstring>
#include <optional>

namespace axiom::renderer {

rhi::RHIResult<std::vector<uint32_t>> ShaderRegistry::readSpirvFile(const std::string& path) {
    std::vector<uint8_t> rawBytes;
    if (!axiom::VFS::readFile(path, rawBytes)) {
        return std::unexpected(rhi::RHIError::invalidDescriptor);
    }

    if (rawBytes.empty() || rawBytes.size() % sizeof(uint32_t) != 0) {
        // SPIR-V ist 32-bit-wortweise aligned - falsche Groesse heisst
        // fast immer "falsche/kaputte Datei", nicht "valides, aber krummes SPIR-V".
        return std::unexpected(rhi::RHIError::invalidDescriptor);
    }

    // memcpy statt reinterpret_cast<uint32_t*>(rawBytes.data()): vector<uint8_t>
    // garantiert keine 4-Byte-Alignment fuer seinen Buffer - direktes Reinterpretieren
    // waere UB. memcpy ist der sichere, portable Weg, die Bytes umzukopieren.
    std::vector<uint32_t> buffer(rawBytes.size() / sizeof(uint32_t));
    std::memcpy(buffer.data(), rawBytes.data(), rawBytes.size());
    return buffer;
}

rhi::RHIResult<ShaderID> ShaderRegistry::loadFromFiles(
    const std::string& vertexSpvPath, const std::string& pixelSpvPath,
    rhi::VertexLayout vertexLayout) {
    auto vertexCode = readSpirvFile(vertexSpvPath);
    if (!vertexCode) return std::unexpected(vertexCode.error());

    auto pixelCode = readSpirvFile(pixelSpvPath);
    if (!pixelCode) return std::unexpected(pixelCode.error());

    uint64_t id = m_nextId++;
    Entry& entry = m_entries[id]; // erzeugt Node an fester, stabiler Adresse

    entry.vertexCode = std::move(*vertexCode);
    entry.pixelCode = std::move(*pixelCode);
    entry.desc.stages = rhi::ShaderStage::vertex | rhi::ShaderStage::pixel;
    entry.desc.vertexSpirv = entry.vertexCode;
    entry.desc.pixelSpirv = entry.pixelCode;
    entry.desc.vertexLayout = std::move(vertexLayout);

    return static_cast<ShaderID>(id);
}

namespace {
    /**
     * @brief Reads text file.
     * @param path The path used by this operation.
     * @return The result of the operation.
     */
    std::optional<std::string> readTextFile(const std::string &path) {
        std::vector<uint8_t> raw;
        if (!axiom::VFS::readFile(path, raw))
            return std::nullopt;
        return std::string(raw.begin(), raw.end());
    }
} // namespace

rhi::RHIResult<ShaderID> ShaderRegistry::compileFromSource(
    const std::string &slangPath, rhi::VertexLayout vertexLayout) {
    auto source = readTextFile(slangPath);
    if (!source) {
        AXIOM_ERROR("ShaderRegistry: Shader nicht lesbar: {}", slangPath);
        return std::unexpected(rhi::RHIError::invalidDescriptor);
    }

    ShaderCompiler compiler;
    auto vertexResult = compiler.compile(*source, slangPath,
                                         ShaderStageKind::vertex);
    if (!vertexResult.errors.empty()) {
        AXIOM_ERROR("Shader-Kompilierung fehlgeschlagen ({}):\n{}",
                    slangPath, vertexResult.errors);
        return std::unexpected(rhi::RHIError::invalidDescriptor);
    }
    if (!vertexResult.warnings.empty()) {
        AXIOM_WARN("Shader-Warnung ({}):\n{}", slangPath, vertexResult.warnings);
    }

    auto pixelResult = compiler.compile(*source, slangPath,
                                        ShaderStageKind::fragment);
    if (!pixelResult.errors.empty()) {
        AXIOM_ERROR("Shader-Kompilierung fehlgeschlagen ({}):\n{}",
                    slangPath, pixelResult.errors);
        return std::unexpected(rhi::RHIError::invalidDescriptor);
    }
    if (!pixelResult.warnings.empty()) {
        AXIOM_WARN("Shader-Warnung ({}):\n{}", slangPath, pixelResult.warnings);
    }

    // Vertex buffer offsets and stride come from the CPU-side vertex structure.
    // Slang supplies the shader locations and types.
    for (const auto& input : vertexResult.inputs) {
        auto attribute = std::find_if(vertexLayout.attributes.begin(), vertexLayout.attributes.end(),
            [&](const auto& item) { return item.location == input.location; });
        if (attribute == vertexLayout.attributes.end() ||
            (attribute->format != input.format &&
             !(attribute->format == rhi::VertexFormat::uint8x4Norm &&
               input.format == rhi::VertexFormat::float32x4))) {
            AXIOM_ERROR("ShaderRegistry: Vertex-Layout passt nicht zu Slang an Location {}", input.location);
            return std::unexpected(rhi::RHIError::invalidDescriptor);
        }
    }

    auto bindings = std::move(vertexResult.bindings);
    for (const auto& binding : pixelResult.bindings) {
        auto existing = std::find_if(bindings.begin(), bindings.end(), [&](const auto& item) {
            return item.set == binding.set && item.binding == binding.binding;
        });
        if (existing == bindings.end()) {
            bindings.push_back(binding);
        } else {
            if (existing->type != binding.type || existing->count != binding.count) {
                AXIOM_ERROR("ShaderRegistry: Widerspruechliches Binding {} in Set {}", binding.binding, binding.set);
                return std::unexpected(rhi::RHIError::invalidDescriptor);
            }
            existing->visibility = existing->visibility | binding.visibility;
        }
    }

    uint64_t id = m_nextId++;
    Entry &entry = m_entries[id]; // erzeugt Node an fester, stabiler Adresse

    entry.vertexCode = std::move(vertexResult.spirv);
    entry.pixelCode = std::move(pixelResult.spirv);
    entry.desc.stages = rhi::ShaderStage::vertex | rhi::ShaderStage::pixel;
    entry.desc.vertexSpirv = entry.vertexCode;
    entry.desc.pixelSpirv = entry.pixelCode;
    entry.desc.bindings = std::move(bindings);
    entry.desc.vertexLayout = std::move(vertexLayout);

    return static_cast<ShaderID>(id);
}

const rhi::ShaderDesc* ShaderRegistry::find(ShaderID id) const {
    auto it = m_entries.find(static_cast<uint64_t>(id));
    if (it == m_entries.end()) return nullptr;
    return &it->second.desc;
}

} // namespace axiom::renderer
