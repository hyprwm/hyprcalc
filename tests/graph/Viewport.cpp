#include <graph/Viewport.hpp>
#include <math/Evaluator.hpp>

#include <gtest/gtest.h>

using namespace Hyprutils::Math;

static void expectNear(const Vector2D& a, const Vector2D& b) {
    EXPECT_NEAR(a.x, b.x, 1e-9);
    EXPECT_NEAR(a.y, b.y, 1e-9);
}

static CViewport viewport(const Vector2D& size) {
    CViewport viewport;
    viewport.setSize(size);
    return viewport;
}

TEST(Viewport, showsTheSameAcrossAtAnySize) {
    for (const auto& size : {Vector2D{400, 300}, Vector2D{1000, 200}}) {
        const auto VIEWPORT = viewport(size);

        expectNear(VIEWPORT.xRange(), {-10, 10});
        // as scaled as x
        expectNear(VIEWPORT.yRange(), Vector2D{-10, 10} * (size.y / size.x));
    }
}

TEST(Viewport, knowsWhatsAcrossBeforeTheSize) {
    expectNear(CViewport{}.xRange(), {-10, 10});
}

TEST(Viewport, yGoesUp) {
    const auto VIEWPORT = viewport({400, 300});

    expectNear(VIEWPORT.toScreen({0, 0}), {200, 150});
    EXPECT_LT(VIEWPORT.toScreen({0, 1}).y, 150);
    expectNear(VIEWPORT.toGraph(VIEWPORT.toScreen({3, -4})), {3, -4});
}

TEST(Viewport, zoomsAroundThePointer) {
    auto           viewport = ::viewport({400, 300});
    const Vector2D POINTER  = {100, 50};
    const auto     UNDER    = viewport.toGraph(POINTER);

    viewport.zoom(2, POINTER);

    expectNear(viewport.toGraph(POINTER), UNDER);
    // half of what it was across
    EXPECT_NEAR(viewport.xRange().y - viewport.xRange().x, 10, 1e-9);
}

TEST(Viewport, pansWithTheDrag) {
    auto           viewport = ::viewport({400, 300});
    const Vector2D FROM     = {100, 50};
    const auto     UNDER    = viewport.toGraph(FROM);

    viewport.pan({30, -20});

    expectNear(viewport.toScreen(UNDER), FROM + Vector2D{30, -20});

    viewport.reset();
    expectNear(viewport.xRange(), {-10, 10});
}

TEST(Viewport, gridStepsAreRound) {
    // 20 across 400 pixels, 0.05 per pixel
    const auto VIEWPORT = viewport({400, 300});

    EXPECT_DOUBLE_EQ(VIEWPORT.gridStep(20), 1);
    EXPECT_DOUBLE_EQ(VIEWPORT.gridStep(21), 2);
    EXPECT_DOUBLE_EQ(VIEWPORT.gridStep(50), 5);
    EXPECT_DOUBLE_EQ(VIEWPORT.gridStep(120), 10);
    EXPECT_NEAR(VIEWPORT.gridStep(3), 0.2, 1e-12);
}

TEST(Viewport, tracesTheClosestSample) {
    const auto                 VIEWPORT = viewport({400, 300});
    const std::vector<SSample> SAMPLES  = {{.x = -2, .y = 4}, {.x = -1, .y = 1}, {.x = 0}, {.x = 1, .y = 1}};

    const auto                 AT = [&](double x) { return VIEWPORT.trace(SAMPLES, VIEWPORT.toScreen({x, 100.0})); };

    EXPECT_EQ(AT(-1.6), (Vector2D{-2, 4}));
    EXPECT_EQ(AT(-1.4), (Vector2D{-1, 1}));
    EXPECT_EQ(AT(-0.2), std::nullopt);
    // past the ends, it's the last there is
    EXPECT_EQ(AT(-9), (Vector2D{-2, 4}));
    EXPECT_EQ(AT(9), (Vector2D{1, 1}));

    EXPECT_EQ(VIEWPORT.trace({}, {}), std::nullopt);
}

TEST(Viewport, curveBreaksAtGaps) {
    const auto                 VIEWPORT = viewport({400, 300});
    const std::vector<SSample> SAMPLES  = {{.x = -2, .y = 1}, {.x = -1, .y = 2}, {.x = 0}, {.x = 1, .y = 2}, {.x = 2, .y = 1}};

    const auto                 CURVE = VIEWPORT.curve(SAMPLES);

    ASSERT_EQ(CURVE.size(), 2);
    EXPECT_EQ(CURVE[0].size(), 2);
    EXPECT_EQ(CURVE[1].size(), 2);
    expectNear(CURVE[1][0], VIEWPORT.toScreen({1, 2}));
}

TEST(Viewport, curveBreaksAtAsymptotes) {
    const auto VIEWPORT = viewport({400, 300});

    // like tan(x) around π/2, and x² going off the top and back
    const std::vector<SSample> ASYMPTOTE = {{.x = 1.4, .y = 5.8}, {.x = 1.5, .y = 14.1}, {.x = 1.6, .y = -34.2}, {.x = 1.7, .y = -7.7}};
    const std::vector<SSample> OFF_TOP   = {{.x = -5, .y = 25}, {.x = 0, .y = 0}, {.x = 5, .y = 25}};

    EXPECT_EQ(VIEWPORT.curve(ASYMPTOTE).size(), 2);
    EXPECT_EQ(VIEWPORT.curve(OFF_TOP).size(), 1);
}
