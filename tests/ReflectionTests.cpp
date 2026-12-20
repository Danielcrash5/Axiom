#include <axiom/reflection/Reflection.h>
#include <axiom/reflection/EngineTypes.h>

#include <gtest/gtest.h>

#include <string>
#include <type_traits>
#include <vector>

namespace {

using axiom::reflection::Expose;
using axiom::reflection::DisplayName;
using axiom::reflection::ScriptVisible;
using axiom::reflection::InspectorVisible;
using axiom::reflection::Range;

struct OtherAnnotation {};

struct VisibilityExample {
    [[=ScriptVisible{}]] int scriptOnly = 1;
    [[=InspectorVisible{}]] [[=Range{0, 10}]] float inspectorOnly = 2;
    [[=ScriptVisible{}]] [[=InspectorVisible{}]] [[=DisplayName{"Shared"}]] float shared = 3;
    int hidden = 4;
};

TEST(Reflection, SeparatesVisibilityAndCopiesRange) {
    using namespace axiom::reflection;
    std::vector<std::string> scriptNames;
    VisitExposedConstants<VisibilityExample, Visibility::Script>(
        [&]<typename, auto>(std::string_view name, DisplayName) { scriptNames.emplace_back(name); });
    EXPECT_EQ(scriptNames, (std::vector<std::string>{"scriptOnly", "shared"}));
    std::vector<std::string> inspectorNames;
    VisitExposedConstants<VisibilityExample, Visibility::Inspector>(
        [&]<typename, auto>(std::string_view name, DisplayName, std::optional<Range>) {
            inspectorNames.emplace_back(name);
        });
    EXPECT_EQ(inspectorNames, (std::vector<std::string>{"inspectorOnly", "shared"}));
    const auto description = Describe<VisibilityExample>("Test::VisibilityExample", "Test");
    ASSERT_EQ(description.members.size(), 3u);
    ASSERT_TRUE(description.members[1].range.has_value());
    EXPECT_DOUBLE_EQ(description.members[1].range->min, 0);
    EXPECT_DOUBLE_EQ(description.members[1].range->max, 10);
    EXPECT_FALSE(description.members[0].range.has_value());
    EXPECT_EQ(description.members[2].displayName, "Shared");
}

struct Base {
    [[=Expose{}]] int health = 10;
    int hidden = 1;
    [[=Expose{}]] virtual void Damage(int amount) { health -= amount; }
    virtual ~Base() = default;
};

class Derived : public Base {
public:
    [[=Expose{}]] [[=DisplayName{"Movement speed"}]] float speed = 2.0f;
    [[=OtherAnnotation{}]] int other = 0;
    void Damage(int amount) override { health -= amount * 2; }

private:
    [[=Expose{}]] int privateValue = 3;
};

struct WithStatic {
    [[=Expose{}]] static int Twice(int value) { return value * 2; }
};

class PrivateDerived : private Base {
public:
    [[=Expose{}]] int own = 1;
};

TEST(Reflection, VisitsOnlyExposedPublicMembersIncludingBases) {
    std::vector<std::string> names;
    axiom::reflection::VisitExposed<Derived>([&]<typename Declaring>(std::string_view name, auto pointer, DisplayName) {
        names.emplace_back(name);
        static_assert(std::is_member_pointer_v<decltype(pointer)>);
    });
    EXPECT_EQ(names, (std::vector<std::string>{"health", "Damage", "speed"}));
    EXPECT_EQ(axiom::reflection::TypeName<Derived>(), "Derived");
}

TEST(Reflection, MemberPointersRemainUsable) {
    Derived object;
    axiom::reflection::VisitExposed<Derived>([&]<typename Declaring>(std::string_view name, auto pointer, DisplayName) {
        if constexpr (std::is_member_object_pointer_v<decltype(pointer)>) {
            if constexpr (std::is_same_v<Declaring, Base>) {
                if (name == "health") object.*pointer = 50;
            } else if constexpr (std::is_same_v<Declaring, Derived>) {
                if (name == "speed") object.*pointer = 4.0f;
            }
        } else if constexpr (std::is_member_function_pointer_v<decltype(pointer)>) {
            if (name == "Damage") (object.*pointer)(5);
        }
    });
    EXPECT_EQ(object.health, 40);
    EXPECT_FLOAT_EQ(object.speed, 4.0f);
}

TEST(Reflection, RegistryOwnsDescriptionsAndRemovesModules) {
    using namespace axiom::reflection;
    TypeRegistry registry;
    const auto id = MakeTypeId("Game::Derived");
    auto description = Describe<Derived>("Game::Derived", "Game");
    ASSERT_EQ(description.members.size(), 3u);
    EXPECT_EQ(description.members[0].name, "health");
    EXPECT_EQ(description.members[0].declaringType, "Base");
    EXPECT_EQ(description.members[1].kind, MemberKind::Function);
    EXPECT_EQ(description.members[2].displayName, "Movement speed");
    EXPECT_FALSE(description.members[0].type.empty());
    EXPECT_TRUE(registry.Register(description));
    EXPECT_FALSE(registry.Register(description));
    description.members.clear();
    ASSERT_NE(registry.Find(id), nullptr);
    EXPECT_EQ(registry.Find(id)->members.size(), 3u);
    registry.RemoveModule("Other");
    EXPECT_NE(registry.Find(id), nullptr);
    registry.RemoveModule("Game");
    EXPECT_EQ(registry.Find(id), nullptr);
}

TEST(Reflection, StaticFunctionsAndInaccessibleBases) {
    using namespace axiom::reflection;
    const auto description = Describe<WithStatic>("Game::WithStatic", "Game");
    ASSERT_EQ(description.members.size(), 1u);
    EXPECT_EQ(description.members[0].kind, MemberKind::Function);
    int result = 0;
    VisitExposed<WithStatic>([&]<typename Declaring>(std::string_view, auto function, DisplayName) {
        result = function(3);
    });
    EXPECT_EQ(result, 6);
    const auto privateDescription = Describe<PrivateDerived>("Game::PrivateDerived", "Game");
    ASSERT_EQ(privateDescription.members.size(), 1u);
    EXPECT_EQ(privateDescription.members[0].name, "own");
}

TEST(Reflection, RegistersEngineComponents) {
    using namespace axiom::reflection;
    TypeRegistry registry;
    ASSERT_TRUE(RegisterEngineTypes(registry));
    EXPECT_FALSE(RegisterEngineTypes(registry));
    const auto* transform = registry.Find(MakeTypeId("Axiom::TransformComponent"));
    ASSERT_NE(transform, nullptr);
    ASSERT_EQ(transform->members.size(), 3u);
    EXPECT_EQ(transform->members[0].name, "Translation");
    EXPECT_EQ(transform->members[1].name, "Rotation");
    EXPECT_EQ(transform->members[2].name, "Scale");
    EXPECT_NE(registry.Find(MakeTypeId("Axiom::QuadRendererComponent")), nullptr);
    EXPECT_NE(registry.Find(MakeTypeId("Axiom::CircleRendererComponent")), nullptr);
    EXPECT_NE(registry.Find(MakeTypeId("Axiom::CameraComponent")), nullptr);
    registry.RemoveModule("Axiom");
    EXPECT_EQ(registry.Find(MakeTypeId("Axiom::TransformComponent")), nullptr);
}

TEST(Reflection, VisitsRealTransformMembers) {
    axiom::TransformComponent transform;
    axiom::reflection::VisitExposedConstants<axiom::TransformComponent, axiom::reflection::Visibility::Inspector>(
        [&]<typename Declaring, auto Pointer>(std::string_view name, DisplayName) {
            if constexpr (std::is_same_v<decltype(Pointer), glm::vec3 Declaring::*>) {
                if (name == "Translation") transform.*Pointer = glm::vec3(3.0f, 4.0f, 5.0f);
            }
        });
    EXPECT_EQ(transform.Translation, glm::vec3(3.0f, 4.0f, 5.0f));
    EXPECT_EQ(transform.Scale, glm::vec3(1.0f));
}

} // namespace
