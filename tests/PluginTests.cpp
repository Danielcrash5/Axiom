#include <axiom/plugins/PluginManager.h>
#include <axiom/ecs/Entity.h>
#include <gtest/gtest.h>
#include <cstring>
#include <chrono>
#include <thread>

TEST(Plugins, ReloadPreservesStateAndFailuresKeepOldModule) {
    axiom::reflection::TypeRegistry registry;
    axiom::PluginManager plugins(registry);
    std::string error;
    ASSERT_TRUE(plugins.load(COUNTER_V1, error)) << error;
    const auto* type = registry.Find(axiom::reflection::MakeTypeId("Counter::Counter"));
    ASSERT_NE(type, nullptr);
    ASSERT_EQ(type->members.size(), 1u);
    EXPECT_EQ(type->members[0].name, "Speed");
    EXPECT_EQ(type->members[0].type, "f32");
    axiom::Scene scene;
    auto entity = scene.createEntity();
    plugins.update(scene, 0.1);
    EXPECT_FLOAT_EQ(entity.getComponent<axiom::TransformComponent>().Translation.x, 1);
    EXPECT_FALSE(plugins.load(COUNTER_V1, error));
    auto value = [&] {
        std::vector<std::byte> bytes;
        if (!plugins.saveState("Counter", bytes, error) || bytes.size() != sizeof(int)) return -1;
        int result;
        std::memcpy(&result, bytes.data(), sizeof(result));
        return result;
    };
    plugins.update(scene, 0.1);
    EXPECT_FLOAT_EQ(entity.getComponent<axiom::TransformComponent>().Translation.x, 2);
    EXPECT_EQ(value(), 2);
    EXPECT_FALSE(plugins.reload("Counter", "missing-plugin.dll", error));
    EXPECT_EQ(value(), 2);
    EXPECT_FALSE(plugins.reload("Counter", COUNTER_V3, error));
    EXPECT_EQ(value(), 2);
    EXPECT_FALSE(plugins.reload("Counter", COUNTER_V4, error));
    EXPECT_EQ(value(), 2);
    EXPECT_FALSE(plugins.reload("Counter", COUNTER_V6, error));
    EXPECT_EQ(value(), 2);
    ASSERT_TRUE(plugins.reload("Counter", COUNTER_V2, error)) << error;
    EXPECT_EQ(value(), 2);
    plugins.update(scene, 0.1);
    EXPECT_FLOAT_EQ(entity.getComponent<axiom::TransformComponent>().Translation.x, 4);
    EXPECT_EQ(value(), 4);
    EXPECT_TRUE(plugins.unload("Counter"));
    EXPECT_EQ(registry.Find(axiom::reflection::MakeTypeId("Counter::Counter")), nullptr);
}

TEST(Plugins, EditorModulesRequireEditorHost) {
    axiom::reflection::TypeRegistry registry;
    std::string error;
    {
        axiom::PluginManager runtime(registry);
        EXPECT_FALSE(runtime.load(COUNTER_V5, error));
        EXPECT_FALSE(runtime.load(COUNTER_V6, error));
    }
    axiom::PluginManager editor(registry, true);
    EXPECT_TRUE(editor.load(COUNTER_V5, error)) << error;
}

TEST(Plugins, WatchesLibraryAndKeepsLastWorkingVersion) {
    namespace fs = std::filesystem;
    const auto path = fs::temp_directory_path() /
        ("axiom-plugin-watch-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".dll");
    struct Cleanup {
        fs::path path;
        ~Cleanup() { std::error_code ec; fs::remove(path, ec); }
    } cleanup{path};
    fs::copy_file(COUNTER_V1, path);
    axiom::reflection::TypeRegistry registry;
    axiom::PluginManager plugins(registry);
    std::string error;
    ASSERT_TRUE(plugins.load(path, error)) << error;
    plugins.setAutoReload("Counter", true);
    plugins.update(0.1);
    auto replace = [&](const char* source) {
        auto previous = fs::last_write_time(path);
        fs::copy_file(source, path, fs::copy_options::overwrite_existing);
        fs::last_write_time(path, previous + std::chrono::seconds(2));
    };
    auto value = [&] {
        std::vector<std::byte> bytes;
        if (!plugins.saveState("Counter", bytes, error) || bytes.size() != sizeof(int)) return -1;
        int result;
        std::memcpy(&result, bytes.data(), sizeof(result));
        return result;
    };
    replace(COUNTER_V2);
    plugins.pollChanges();
    std::this_thread::sleep_for(std::chrono::milliseconds(220));
    plugins.pollChanges();
    plugins.update(0.1);
    EXPECT_EQ(value(), 3);
    replace(COUNTER_V3);
    plugins.pollChanges();
    std::this_thread::sleep_for(std::chrono::milliseconds(220));
    plugins.pollChanges();
    EXPECT_EQ(plugins.takeErrors().size(), 1u);
    plugins.update(0.1);
    EXPECT_EQ(value(), 5);
    EXPECT_TRUE(plugins.takeErrors().empty());
}
