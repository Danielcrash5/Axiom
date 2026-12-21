#include <axiom/ecs/SystemManager.h>
#include <ScriptDemo.h>
#include <axiom/scripting/InputBindings.h>
#include <axiom/scripting/ScriptContext.h>
#include <axiom/scripting/ScriptSystem.h>
#include <lunaris/function.h>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <filesystem>
#include <fstream>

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
    system.preUpdate(scene, 0.1);
    system.update(scene, 0.1);
    system.preUpdate(scene, 0.1);
    system.update(scene, 0.1);
    EXPECT_EQ(CountingScript::creates, 1);
    EXPECT_EQ(CountingScript::updates, 2);
    entity.getComponent<axiom::ScriptComponent>() = axiom::ScriptComponent::Native<CountingScript>();
    system.preUpdate(scene, 0.1);
    system.update(scene, 0.1);
    EXPECT_EQ(CountingScript::creates, 2);
    EXPECT_EQ(CountingScript::destroys, 1);
    entity.removeComponent<axiom::ScriptComponent>();
    system.preUpdate(scene, 0.1);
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
    system.preUpdate(scene, 0.25);
    system.update(scene, 0.25);
    EXPECT_EQ(entity.getComponent<axiom::TransformComponent>().Translation, glm::vec3(11, 0.25f, 0));
    EXPECT_EQ(system.takeErrors().size(), 1u);
    system.preUpdate(scene, 0.5);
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
    axiom::SystemManager().destroyPending(*scene);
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
    struct MountCleanup {
        ~MountCleanup() { axiom::VFS::unmount("demo"); }
    } cleanup;
    ASSERT_TRUE(axiom::VFS::mount("demo", std::filesystem::path(AXIOM_TEST_SCRIPT_PATH).parent_path().string()));
    axiom::Scene scene;
    auto entity = scene.createEntity("Marker");
    entity.addComponent<axiom::ScriptComponent>(axiom::ScriptComponent::Luau("demo://reflection_demo.luau"));
    axiom::ScriptSystem system;
    system.preUpdate(scene, 0.5);
    system.update(scene, 0.5);
    EXPECT_TRUE(system.takeErrors().empty());
    EXPECT_GT(entity.getComponent<axiom::TransformComponent>().Translation.x, 0.0f);
    EXPECT_FLOAT_EQ(entity.getComponent<axiom::TransformComponent>().Translation.y, -65.0f);
}

namespace {
struct TempScripts {
    std::filesystem::path directory = std::filesystem::temp_directory_path() / "axiom_script_tests";
    TempScripts() {
        std::filesystem::create_directories(directory);
        EXPECT_TRUE(axiom::VFS::mount("tmp", directory.string()));
    }
    ~TempScripts() {
        axiom::VFS::unmount("tmp");
        std::filesystem::remove_all(directory);
    }
    axiom::Entity spawn(axiom::Scene& scene, const std::string& file, const std::string& source) {
        std::ofstream(directory / file) << source;
        auto entity = scene.createEntity();
        entity.addComponent<axiom::ScriptComponent>(axiom::ScriptComponent::Luau("tmp://" + file));
        return entity;
    }
};

float x(axiom::Entity entity) { return entity.getComponent<axiom::TransformComponent>().Translation.x; }

const char* const kPhases = R"(
    local transform = script.entity:getComponent(TransformComponent)
    local value = 0
    local function push(digit)
        return function() value = value * 10 + digit; transform.Translation = Vec3.new(value, 0, 0) end
    end
    return { onPreUpdate = push(1), onFixedUpdate = push(2), onUpdate = push(3), onPostUpdate = push(4) }
)";
}

TEST(Scripting, AllPhasesRunAndInstancesKeepTheirOwnState) {
    TempScripts scripts;
    axiom::Scene scene;
    auto first = scripts.spawn(scene, "phases.luau", kPhases);
    auto second = scripts.spawn(scene, "phases.luau", kPhases);
    axiom::ScriptSystem system;
    system.preUpdate(scene, 0.1);
    system.update(scene, 0.1);
    system.fixedUpdate(scene, 0.1);
    system.postUpdate(scene, 0.1);
    EXPECT_FLOAT_EQ(x(first), 1324.0f);
    EXPECT_FLOAT_EQ(x(second), 1324.0f);
    EXPECT_TRUE(system.takeErrors().empty());
}

TEST(Scripting, EndlessLoopIsStoppedAndOtherScriptsContinue) {
    TempScripts scripts;
    axiom::Scene scene;
    scripts.spawn(scene, "loop.luau",
                  "return { onUpdate = function() while true do pcall(function() while true do end end) end end }");
    auto healthy = scripts.spawn(scene, "phases.luau", kPhases);
    axiom::ScriptSystem system;
    system.preUpdate(scene, 0.1);
    system.update(scene, 0.1);
    system.postUpdate(scene, 0.1);
    EXPECT_EQ(system.takeErrors().size(), 1u);
    EXPECT_FLOAT_EQ(x(healthy), 134.0f);
}

TEST(Scripting, FilesAreCompiledOnceUntilReload) {
    TempScripts scripts;
    axiom::Scene scene;
    const std::string one = "local t = script.entity:getComponent(TransformComponent) "
                            "return { onCreate = function() t.Translation = Vec3.new(1, 0, 0) end }";
    scripts.spawn(scene, "cached.luau", one);
    axiom::ScriptSystem system;
    system.preUpdate(scene, 0.1);

    std::string two = one;
    two.replace(two.find("new(1"), 5, "new(2");
    auto later = scripts.spawn(scene, "cached.luau", two);
    system.preUpdate(scene, 0.1);
    EXPECT_FLOAT_EQ(x(later), 1.0f);

    system.reloadScripts();
    system.preUpdate(scene, 0.1);
    EXPECT_FLOAT_EQ(x(later), 2.0f);
    EXPECT_TRUE(system.takeErrors().empty());
}

TEST(Scripting, ScriptsCannotChangeBuiltins) {
    TempScripts scripts;
    axiom::Scene scene;
    scripts.spawn(scene, "evil.luau", "math.sin = nil return {}");
    axiom::ScriptSystem system;
    system.preUpdate(scene, 0.1);
    EXPECT_EQ(system.takeErrors().size(), 1u);
}

TEST(Scripting, ErrorsKeepTheirLineNumberAndNonTablesAreRejected) {
    TempScripts scripts;
    axiom::Scene scene;
    scripts.spawn(scene, "line.luau", "--!strict\nlocal a = 1\nerror('boom') -- trailing comment");
    scripts.spawn(scene, "nothing.luau", "local a = 1 -- returns nothing");
    axiom::ScriptSystem system;
    system.preUpdate(scene, 0.1);
    const auto errors = system.takeErrors();
    ASSERT_EQ(errors.size(), 2u);
    const std::string all = errors[0] + errors[1];
    EXPECT_NE(all.find("line.luau:3"), std::string::npos) << all;
    EXPECT_NE(all.find("must return a table"), std::string::npos) << all;
}

TEST(Scripting, CallbacksSeeTheirOwnScriptEntity) {
    TempScripts scripts;
    axiom::Scene scene;
    const std::string source = "return { onUpdate = function() "
        "local t = script.entity:getComponent(TransformComponent) "
        "t.Translation = Vec3.new(t.Translation.x + 1, 0, 0) end }";
    auto first = scripts.spawn(scene, "own.luau", source);
    auto second = scripts.spawn(scene, "own.luau", source);
    second.getComponent<axiom::TransformComponent>().Translation.x = 10.0f;
    axiom::ScriptSystem system;
    system.preUpdate(scene, 0.1);
    system.update(scene, 0.1);
    EXPECT_TRUE(system.takeErrors().empty());
    EXPECT_FLOAT_EQ(x(first), 1.0f);
    EXPECT_FLOAT_EQ(x(second), 11.0f);
}

namespace {
struct DestroyingScript : axiom::NativeScript {
    static inline int updates = 0, destroys = 0;
    static inline bool readInDestroy = false;
    void onUpdate(double) override { ++updates; entity().destroy(); entity().destroy(); }
    void onDestroy() override {
        ++destroys;
        readInDestroy = entity().hasComponent<axiom::TransformComponent>();
        entity().destroy();
    }
};
}

TEST(Scripting, DestructionIsDeferredAndOnDestroyCanReadComponents) {
    DestroyingScript::updates = DestroyingScript::destroys = 0;
    DestroyingScript::readInDestroy = false;
    axiom::Scene scene;
    axiom::SystemManager systems;
    systems.addSystem<axiom::ScriptSystem>();
    auto entity = scene.createEntity();
    entity.addComponent<axiom::ScriptComponent>(axiom::ScriptComponent::Native<DestroyingScript>());
    const auto id = entity.getId();

    systems.preUpdate(scene, 0.1);
    systems.update(scene, 0.1);
    EXPECT_TRUE(scene.findEntity(id));
    EXPECT_EQ(DestroyingScript::destroys, 0);
    systems.update(scene, 0.1);
    EXPECT_EQ(DestroyingScript::updates, 1);

    systems.destroyPending(scene);
    EXPECT_FALSE(scene.findEntity(id));
    EXPECT_EQ(DestroyingScript::destroys, 1);
    EXPECT_TRUE(DestroyingScript::readInDestroy);
}

TEST(Scripting, StoppingASceneWithPendingEntitiesDestroysScriptsOnce) {
    DestroyingScript::destroys = 0;
    axiom::Scene scene;
    axiom::SystemManager systems;
    systems.addSystem<axiom::ScriptSystem>();
    auto entity = scene.createEntity();
    entity.addComponent<axiom::ScriptComponent>(axiom::ScriptComponent::Native<DestroyingScript>());
    systems.preUpdate(scene, 0.1);
    entity.destroy();
    systems.stopScene(scene);
    systems.destroyPending(scene);
    EXPECT_EQ(DestroyingScript::destroys, 1);
}

TEST(Scripting, TestbedDemoBehavesAsDescribed) {
    struct MountCleanup {
        ~MountCleanup() { axiom::VFS::unmount("game"); }
    } cleanup;
    const auto assets = std::filesystem::path(AXIOM_TEST_SCRIPT_PATH).parent_path().parent_path();
    ASSERT_TRUE(axiom::VFS::mount("game", assets.string()));
    axiom::Scene scene;
    testbed::buildScriptDemo(scene);
    axiom::SystemManager systems;
    auto scripts = systems.addSystem<axiom::ScriptSystem>();
    axiom::InputSystem input;
    axiom::scripting::RegisterInputBindings(*scripts, input);
    std::vector<std::string> errors;
    for (int frame = 0; frame < 70; ++frame) { // 7 simulated seconds
        systems.preUpdate(scene, 0.1);
        systems.update(scene, 0.1);
        systems.fixedUpdate(scene, 0.1);
        systems.postUpdate(scene, 0.1);
        systems.destroyPending(scene);
        for (auto& error : scripts->takeErrors()) errors.push_back(error);
    }
    ASSERT_EQ(errors.size(), 2u);
    EXPECT_NE(errors[0].find("intentional demo error"), std::string::npos) << errors[0];
    EXPECT_NE(errors[1].find("time limit"), std::string::npos) << errors[1];
    EXPECT_NE(errors[1].find("[Timeout] game://scripts/demo_timeout.luau"), std::string::npos) << errors[1];
    int entities = 0;
    for (const auto& entity : scene.getAllEntities()) {
        ++entities;
        EXPECT_NE(entity->getName(), "Doomed");
        if (entity->getName() == "Phases")
            EXPECT_FLOAT_EQ(entity->getComponent<axiom::QuadRendererComponent>().Color.g, 0.9f);
    }
    EXPECT_EQ(entities, 24);
}

namespace {
// An InputSystem with the action "Jump" bound to one key.
struct JumpInput {
    axiom::InputSystem system;
    axiom::InputControl key{axiom::InputSource::keyboard, axiom::key::space};
    JumpInput() {
        auto context = std::make_shared<axiom::InputContext>("test");
        context->getActionMap().bindButton("Jump", key);
        system.registerContext(context);
        system.pushContext("test");
        system.update();
    }
    void set(float value) {
        system.submit(key, value);
        system.update();
    }
};
}

TEST(Scripting, FixedStepsSeeEveryPressExactlyOnce) {
    JumpInput input;
    input.set(1.0f);
    input.set(0.0f); // released again before any fixed step ran
    EXPECT_FALSE(input.system.wasActionPressed("Jump"));
    input.system.beginFixedStep();
    EXPECT_TRUE(input.system.wasActionPressed("Jump"));
    EXPECT_TRUE(input.system.wasActionReleased("Jump"));
    input.system.endFixedStep();
    input.system.beginFixedStep();
    EXPECT_FALSE(input.system.wasActionPressed("Jump"));
    input.system.endFixedStep();
}

TEST(Scripting, LuauCanReadInput) {
    TempScripts scripts;
    axiom::Scene scene;
    auto reader = scripts.spawn(scene, "input.luau", R"(
        local transform = script.entity:getComponent(TransformComponent)
        return { onUpdate = function()
            local axis = Input.getAxis2D("missing")
            local pressed = Input.wasActionPressed("Jump") and Input.isActionPressed("Jump")
            local idle = Input.isKeyPressed("Space") or Input.isGamepadPressed("a", 0) or Input.isJoystickConnected(0)
            transform.Translation = Vec3.new(if pressed and not idle then 1 else 0, axis.x, 0)
        end }
    )");
    scripts.spawn(scene, "typo.luau", "return { onUpdate = function() Input.isKeyPressed('Spcae') end }");
    scripts.spawn(scene, "raw.luau", "return { onFixedUpdate = function() Input.wasKeyPressed('Space') end }");
    scripts.spawn(scene, "frozen.luau", "Input.isKeyPressed = nil return {}");

    JumpInput input;
    axiom::ScriptSystem system;
    axiom::scripting::RegisterInputBindings(system, input.system);
    system.preUpdate(scene, 0.1);
    input.set(1.0f);
    system.update(scene, 0.1);
    input.system.beginFixedStep();
    system.fixedUpdate(scene, 0.1);
    input.system.endFixedStep();

    EXPECT_FLOAT_EQ(x(reader), 1.0f);
    const auto errors = system.takeErrors();
    ASSERT_EQ(errors.size(), 3u);
    const std::string all = errors[0] + errors[1] + errors[2];
    EXPECT_NE(all.find("Unknown key: Spcae"), std::string::npos) << all;
    EXPECT_NE(all.find("use an action"), std::string::npos) << all;
    EXPECT_NE(all.find("readonly"), std::string::npos) << all;
}
