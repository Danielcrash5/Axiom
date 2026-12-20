#include <axiom/scripting/ScriptContext.h>
#include <axiom/scripting/ScriptSystem.h>
#include <lunaris/function.h>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <filesystem>

namespace {
struct CountingScript : axiom::NativeScript {
    static inline int creates = 0, updates = 0, destroys = 0;
    void onCreate() override { ++creates; }
    void onUpdate(double) override { ++updates; }
    void onDestroy() override { ++destroys; }
};
}

TEST(Scripting, NativeLifecycleAndReplacement) {
    CountingScript::creates = CountingScript::updates = CountingScript::destroys = 0;
    axiom::Scene scene;
    auto entity = scene.createEntity();
    entity.addComponent<axiom::ScriptComponent>(axiom::ScriptComponent::Native<CountingScript>());
    axiom::ScriptSystem system;
    system.update(scene, 0.1);
    system.update(scene, 0.1);
    EXPECT_EQ(CountingScript::creates, 1);
    EXPECT_EQ(CountingScript::updates, 2);
    entity.getComponent<axiom::ScriptComponent>() = axiom::ScriptComponent::Native<CountingScript>();
    system.update(scene, 0.1);
    EXPECT_EQ(CountingScript::creates, 2);
    EXPECT_EQ(CountingScript::destroys, 1);
    entity.removeComponent<axiom::ScriptComponent>();
    system.update(scene, 0.1);
    EXPECT_EQ(CountingScript::destroys, 2);
    EXPECT_TRUE(system.takeErrors().empty());
}

TEST(Scripting, LuauLifecycleAndFailureIsolation) {
    struct MountCleanup {
        ~MountCleanup() { axiom::VFS::unmount("script_test"); }
    } cleanup;
    ASSERT_TRUE(axiom::VFS::mount("script_test", std::filesystem::path(AXIOM_TEST_SCRIPT_PATH).parent_path().string()));
    axiom::Scene scene;
    auto entity = scene.createEntity();
    const std::string path = "script_test://lifecycle_test.luau";
    entity.addComponent<axiom::ScriptComponent>(axiom::ScriptComponent::Luau(path));
    auto invalid = scene.createEntity();
    invalid.addComponent<axiom::ScriptComponent>(axiom::ScriptComponent::Luau("script_test://missing.luau"));
    axiom::ScriptSystem system;
    system.update(scene, 0.25);
    EXPECT_EQ(entity.getComponent<axiom::TransformComponent>().Translation, glm::vec3(11, 0.25f, 0));
    EXPECT_EQ(system.takeErrors().size(), 1u);
    system.update(scene, 0.5);
    EXPECT_EQ(entity.getComponent<axiom::TransformComponent>().Translation, glm::vec3(12, 0.5f, 0));
    EXPECT_TRUE(system.takeErrors().empty());
    system.stopScene(scene);
    EXPECT_EQ(entity.getComponent<axiom::TransformComponent>().Translation, glm::vec3(-1, 0, 0));
}

TEST(Scripting, ReflectedComponentsCanBeEditedFromLuau) {
    lunaris::State state;
    lunaris::TypeDeclarations declarations;
    axiom::scripting::RegisterEngineBindings(state, declarations);

    axiom::Scene scene;
    auto entity = scene.createEntity();
    entity.addComponent<axiom::CircleRendererComponent>();
    axiom::scripting::SetScriptContext(state, declarations, scene, entity);

    const auto result = state.script(R"(
        local transform = script.entity:getComponent(TransformComponent)
        transform.Translation = Vec3.new(3, 4, 5)
        transform.Scale = Vec3.new(2, 2, 1)
        local circle = script.entity:getComponent(CircleRendererComponent)
        circle.Thickness = 0.5
        circle.Color = Vec4.new(0, 1, 0, 1)
        return transform.Translation.x, circle.Thickness
    )");
    EXPECT_FLOAT_EQ(result.get<float>(0), 3.0f);
    EXPECT_FLOAT_EQ(result.get<float>(1), 0.5f);
    EXPECT_EQ(entity.getComponent<axiom::TransformComponent>().Translation, glm::vec3(3, 4, 5));
    EXPECT_EQ(entity.getComponent<axiom::TransformComponent>().Scale, glm::vec3(2, 2, 1));
    EXPECT_EQ(entity.getComponent<axiom::CircleRendererComponent>().Color, glm::vec4(0, 1, 0, 1));
    EXPECT_FLOAT_EQ(entity.getComponent<axiom::CircleRendererComponent>().Thickness, 0.5f);
    EXPECT_FALSE(state.safeScript("return script.entity:getComponent({})").has_value());
    EXPECT_FALSE(state.safeScript("return script.entity:getComponent(CameraComponent)").has_value());

    const std::string source = declarations.render();
    EXPECT_NE(source.find("TransformComponent"), std::string::npos);
    EXPECT_NE(source.find("Translation"), std::string::npos);
    EXPECT_NE(source.find("Vec3"), std::string::npos);
}

TEST(Scripting, HandlesResolveEcsComponentsAfterStorageMoves) {
    auto scene = std::make_shared<axiom::Scene>();
    auto entity = scene->createEntity("Script target");
    lunaris::State state;
    lunaris::TypeDeclarations declarations;
    axiom::scripting::RegisterEngineBindings(state, declarations);
    axiom::scripting::SetScriptContext(state, declarations, *scene, entity);
    (void)state.script(R"(saved = script.entity:getComponent(TransformComponent))");

    // Adding a component moves the entity to another Flecs table.
    entity.addComponent<axiom::QuadRendererComponent>();
    (void)state.script("saved.Translation = Vec3.new(7, 8, 9)");
    EXPECT_EQ(entity.getComponent<axiom::TransformComponent>().Translation, glm::vec3(7, 8, 9));

    entity.removeComponent<axiom::TransformComponent>();
    EXPECT_FALSE(state.safeScript("return saved.Translation").has_value());
    scene->destroyEntity(entity);
    EXPECT_FALSE(state.safeScript("return saved.Translation").has_value());
}

TEST(Scripting, HandlesRejectDestroyedScenes) {
    auto scene = std::make_unique<axiom::Scene>();
    auto entity = scene->createEntity();
    lunaris::State state;
    lunaris::TypeDeclarations declarations;
    axiom::scripting::RegisterEngineBindings(state, declarations);
    axiom::scripting::SetScriptContext(state, declarations, *scene, entity);
    (void)state.script(R"(saved = script.entity:getComponent(TransformComponent))");
    scene.reset();
    EXPECT_FALSE(state.safeScript("return saved.Translation").has_value());
}

TEST(Scripting, TestbedScriptUpdatesEntity) {
    axiom::Scene scene;
    auto entity = scene.createEntity("Marker");
    lunaris::State state;
    state.openLibraries(lunaris::Library::base, lunaris::Library::math);
    lunaris::TypeDeclarations declarations;
    axiom::scripting::RegisterEngineBindings(state, declarations);
    axiom::scripting::SetScriptContext(state, declarations, scene, entity);
    auto result = state.safeScriptFile(AXIOM_TEST_SCRIPT_PATH);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 1u);
    auto update = result->get<lunaris::Function>(0);
    auto updated = update.safeCall(0.5);
    ASSERT_TRUE(updated.has_value()) << (updated ? "" : updated.error().what());
    EXPECT_GT(entity.getComponent<axiom::TransformComponent>().Translation.x, 0.0f);
    EXPECT_FLOAT_EQ(entity.getComponent<axiom::TransformComponent>().Translation.y, -65.0f);
}
