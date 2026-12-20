#include <Gameplay/CollectGame.h>
#include <gtest/gtest.h>

TEST(CollectGame, CollectsAllPickupsAndResets) {
    testbed::CollectGame game;
    for (auto target : testbed::CollectGame::pickups) {
        for (int i = 0; i < 100 && glm::distance(game.player, target) > 3; ++i)
            game.update(glm::normalize(target - game.player), 0.1f);
    }
    EXPECT_TRUE(game.won());
    game.reset();
    EXPECT_FALSE(game.won());
    EXPECT_EQ(game.player, glm::vec2(0, -30));
}

TEST(CollectGame, LimitsMovementAndBounds) {
    testbed::CollectGame game;
    game.update({1, 1}, 100);
    EXPECT_NEAR(glm::distance(game.player, glm::vec2(0, -30)), 4.0f, 0.001f);
    for (int i = 0; i < 100; ++i) game.update({1, 0}, 0.1f);
    EXPECT_FLOAT_EQ(game.player.x, 50);
}
