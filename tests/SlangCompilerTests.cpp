#include <axiom/renderer/ShaderCompiler.h>
#include <axiom/assets/VFS.h>
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace axiom::renderer;

TEST(SlangCompilerTest, ReflectsVertexInputsAndResources) {
    ShaderCompiler compiler;
    const auto result = compiler.compile(R"(
        struct Constants { float4x4 transform; };
        [[vk::binding(3, 2)]] ConstantBuffer<Constants> constants;
        struct Input {
            [[vk::location(0)]] float3 position : POSITION;
            [[vk::location(1)]] float4 color : COLOR0;
        };
        [shader("vertex")]
        float4 vertexMain(Input input) : SV_Position {
            return mul(constants.transform, float4(input.position + input.color.xyz, 1));
        }
    )", "reflection.slang", ShaderStageKind::vertex);
    ASSERT_TRUE(result.errors.empty()) << result.errors;
    ASSERT_FALSE(result.spirv.empty());
    EXPECT_EQ(result.spirv[0], 0x07230203u);
    ASSERT_EQ(result.inputs.size(), 2u);
    EXPECT_EQ(result.inputs[0].location, 0u);
    EXPECT_EQ(result.inputs[0].format, rhi::VertexFormat::float32x3);
    EXPECT_EQ(result.inputs[1].location, 1u);
    EXPECT_EQ(result.inputs[1].format, rhi::VertexFormat::float32x4);
    ASSERT_EQ(result.bindings.size(), 1u);
    EXPECT_EQ(result.bindings[0].set, 2u);
    EXPECT_EQ(result.bindings[0].binding, 3u);
    EXPECT_EQ(result.bindings[0].type, rhi::BindingType::uniformBuffer);
}

TEST(SlangCompilerTest, ReportsInvalidSource) {
    auto result = ShaderCompiler{}.compile("this is not valid Slang", "invalid.slang",
                                           ShaderStageKind::fragment);
    EXPECT_FALSE(result.errors.empty());
    EXPECT_TRUE(result.spirv.empty());
}

TEST(SlangCompilerTest, CompilesBundledShaders) {
    const auto dir = std::filesystem::path(AXIOM_ENGINE_ASSET_PATH) / "shaders/Renderer2D";
    for (const char* name : {"Quad.slang", "Line.slang", "Circle.slang", "Skinned.slang"}) {
        SCOPED_TRACE(name);
        auto path = dir / name;
        std::ifstream file(path);
        ASSERT_TRUE(file);
        std::string source{std::istreambuf_iterator<char>(file), {}};
        for (auto stage : {ShaderStageKind::vertex, ShaderStageKind::fragment}) {
            auto result = ShaderCompiler{}.compile(source, path.string(), stage);
            EXPECT_TRUE(result.errors.empty()) << result.errors;
            EXPECT_FALSE(result.spirv.empty());
        }
    }
}


TEST(SlangCompilerTest, CompilesTestbedShaders) {
    const auto dir = std::filesystem::path(AXIOM_ENGINE_ASSET_PATH).parent_path()
                     .parent_path() / "testbed/assets/shaders";
    for (const char* name : {"SkinnedColor.slang", "Textured.slang"}) {
        SCOPED_TRACE(name);
        auto path = dir / name;
        std::ifstream file(path);
        ASSERT_TRUE(file);
        std::string source{std::istreambuf_iterator<char>(file), {}};
        for (auto stage : {ShaderStageKind::vertex, ShaderStageKind::fragment}) {
            auto result = ShaderCompiler{}.compile(source, path.string(), stage);
            EXPECT_TRUE(result.errors.empty()) << result.errors;
            EXPECT_FALSE(result.spirv.empty());
        }
    }
}


TEST(SlangCompilerTest, ImportsModulesFromVfsMount) {
    const auto assets = std::filesystem::path(AXIOM_ENGINE_ASSET_PATH);
    ASSERT_TRUE(axiom::VFS::mount("slangtest", assets.string()));
    const auto path = std::string("slangtest://shaders/Renderer2D/Line.slang");
    std::vector<uint8_t> bytes;
    const bool read = axiom::VFS::readFile(path, bytes);
    EXPECT_TRUE(read);
    if (read) {
        const std::string source(bytes.begin(), bytes.end());
        auto result = ShaderCompiler{}.compile(source, path, ShaderStageKind::vertex);
        EXPECT_TRUE(result.errors.empty()) << result.errors;
        EXPECT_FALSE(result.spirv.empty());
    }
    axiom::VFS::unmount("slangtest");
}

TEST(SlangCompilerTest, ReportsMissingImport) {
    auto result = ShaderCompiler{}.compile(
        R"(import MissingAxiomModule; [shader("vertex")] float4 vertexMain() : SV_Position { return 0; })",
        "missing.slang", ShaderStageKind::vertex);
    EXPECT_FALSE(result.errors.empty());
    EXPECT_TRUE(result.spirv.empty());
}
