#include <axiom/plugins/PluginManager.h>
#include <gtest/gtest.h>
#include <cstring>

TEST(Plugins, ReloadPreservesStateAndFailuresKeepOldModule) {
    axiom::reflection::TypeRegistry registry;
    axiom::PluginManager plugins(registry);
    std::string error;
    ASSERT_TRUE(plugins.load(COUNTER_V1, error)) << error;
    EXPECT_NE(registry.Find(axiom::reflection::MakeTypeId("Counter::Counter")), nullptr);
    EXPECT_FALSE(plugins.load(COUNTER_V1, error));
    auto value = [&] {
        std::vector<std::byte> bytes;
        if (!plugins.saveState("Counter", bytes, error) || bytes.size() != sizeof(int)) return -1;
        int result;
        std::memcpy(&result, bytes.data(), sizeof(result));
        return result;
    };
    plugins.update(0.1);
    EXPECT_EQ(value(), 1);
    EXPECT_FALSE(plugins.reload("Counter", "missing-plugin.dll", error));
    EXPECT_EQ(value(), 1);
    EXPECT_FALSE(plugins.reload("Counter", COUNTER_V3, error));
    EXPECT_EQ(value(), 1);
    ASSERT_TRUE(plugins.reload("Counter", COUNTER_V2, error)) << error;
    EXPECT_EQ(value(), 1);
    plugins.update(0.1);
    EXPECT_EQ(value(), 3);
    EXPECT_TRUE(plugins.unload("Counter"));
    EXPECT_EQ(registry.Find(axiom::reflection::MakeTypeId("Counter::Counter")), nullptr);
}
