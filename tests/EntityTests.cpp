#include <axiom/ecs/Entity.h>
#include <gtest/gtest.h>
#include <string>
#include <vector>

TEST(Entity, HasOneNameAndAnyNumberOfTags) {
    axiom::Scene scene;
    auto entity = scene.createEntity("Player");
    entity.addTag("friendly");
    entity.addTag("burning");
    entity.addTag("burning");
    EXPECT_EQ(entity.getName(), "Player");
    EXPECT_EQ(entity.getTags(), (std::vector<std::string>{"burning", "friendly"}));
    entity.removeTag("burning");
    EXPECT_FALSE(entity.hasTag("burning"));
    EXPECT_TRUE(entity.hasTag("friendly"));
    EXPECT_THROW(entity.addTag(""), std::invalid_argument);
}

TEST(Entity, LookingUpATagCreatesNothing) {
    axiom::Scene scene;
    auto entity = scene.createEntity();
    EXPECT_FALSE(entity.hasTag("typo"));
    entity.removeTag("typo");
    EXPECT_FALSE(scene.findTag("typo"));
}

TEST(Entity, TagsCanBeUsedInQueries) {
    axiom::Scene scene;
    scene.createEntity().addTag("enemy");
    scene.createEntity();
    int count = 0;
    scene.view<axiom::NameComponent>().each([&](flecs::entity entity, axiom::NameComponent&) {
        if (entity.has(scene.findTag("enemy"))) ++count;
    });
    EXPECT_EQ(count, 1);
}
