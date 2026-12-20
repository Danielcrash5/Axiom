#include <axiom/scripting/EngineBindings.h>
#include <lunaris/function.h>
#include <gtest/gtest.h>
#include <memory>
#include <string>

TEST(Scripting, ReflectedComponentsCanBeEditedFromLuau) {
    lunaris::State state;
    lunaris::TypeDeclarations declarations;
    axiom::scripting::RegisterEngineBindings(state, declarations);

    auto transform = std::make_shared<axiom::TransformComponent>();
    auto circle = std::make_shared<axiom::CircleRendererComponent>();
    state.setFunction("getTransform", [transform] {
        return axiom::scripting::ComponentHandle<axiom::TransformComponent>(transform);
    });
    state.setFunction("getCircle", [circle] {
        return axiom::scripting::ComponentHandle<axiom::CircleRendererComponent>(circle);
    });

    const auto result = state.script(R"(
        local transform = getTransform()
        transform.Translation = Vec3.new(3, 4, 5)
        transform.Scale = Vec3.new(2, 2, 1)
        local circle = getCircle()
        circle.Thickness = 0.5
        circle.Color = Vec4.new(0, 1, 0, 1)
        return transform.Translation.x, circle.Thickness
    )");
    EXPECT_FLOAT_EQ(result.get<float>(0), 3.0f);
    EXPECT_FLOAT_EQ(result.get<float>(1), 0.5f);
    EXPECT_EQ(transform->Translation, glm::vec3(3, 4, 5));
    EXPECT_EQ(transform->Scale, glm::vec3(2, 2, 1));
    EXPECT_EQ(circle->Color, glm::vec4(0, 1, 0, 1));
    EXPECT_FLOAT_EQ(circle->Thickness, 0.5f);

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
    state.setFunction("getTransform", [scene, entity] {
        return axiom::scripting::MakeComponentHandle<axiom::TransformComponent>(*scene, entity);
    });
    (void)state.script("saved = getTransform()");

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
    auto handle = axiom::scripting::MakeComponentHandle<axiom::TransformComponent>(*scene, entity);
    lunaris::State state;
    lunaris::TypeDeclarations declarations;
    axiom::scripting::RegisterEngineBindings(state, declarations);
    state.setFunction("getTransform", [handle] { return handle; });
    (void)state.script("saved = getTransform()");
    scene.reset();
    EXPECT_FALSE(state.safeScript("return saved.Translation").has_value());
}

TEST(Scripting, TestbedScriptUpdatesEntity) {
    axiom::Scene scene;
    auto entity = scene.createEntity("Marker");
    auto handle = axiom::scripting::MakeComponentHandle<axiom::TransformComponent>(scene, entity);
    lunaris::State state;
    state.openLibraries(lunaris::Library::base, lunaris::Library::math);
    lunaris::TypeDeclarations declarations;
    axiom::scripting::RegisterEngineBindings(state, declarations);
    state.setFunction("getScriptTransform", [handle] { return handle; });
    auto result = state.safeScriptFile(AXIOM_TEST_SCRIPT_PATH);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 1u);
    auto update = result->get<lunaris::Function>(0);
    auto updated = update.safeCall(0.5);
    ASSERT_TRUE(updated.has_value()) << (updated ? "" : updated.error().what());
    EXPECT_GT(entity.getComponent<axiom::TransformComponent>().Translation.x, 0.0f);
    EXPECT_FLOAT_EQ(entity.getComponent<axiom::TransformComponent>().Translation.y, -65.0f);
}
