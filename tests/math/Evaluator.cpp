#include <math/Evaluator.hpp>

#include <gtest/gtest.h>

#include <cmath>

// loading the definitions takes a while, and there can only be one at a time
static CEvaluator& evaluator() {
    static CEvaluator evaluator;
    return evaluator;
}

TEST(Evaluator, followsPrecedence) {
    EXPECT_EQ(evaluator().evaluate("2+3*4"), "14");
    EXPECT_EQ(evaluator().evaluate("(2+3)*4"), "20");
}

TEST(Evaluator, takesWhatTheKeypadTypes) {
    EXPECT_EQ(evaluator().evaluate("2+3×4"), "14");
    EXPECT_EQ(evaluator().evaluate("10÷4"), "2.5");
    EXPECT_EQ(evaluator().evaluate("7−10"), "−3");
    EXPECT_EQ(evaluator().evaluate("√(16)"), "4");
    EXPECT_EQ(evaluator().evaluate("3²"), "9");
    EXPECT_EQ(evaluator().evaluate("5!"), "120");
    EXPECT_EQ(evaluator().evaluate("200×10%"), "20");
    EXPECT_EQ(evaluator().evaluate("log10(1000)"), "3");
    EXPECT_EQ(evaluator().evaluate("ln(e)"), "1");
    EXPECT_EQ(evaluator().evaluate("4⁻¹"), "0.25");
    EXPECT_EQ(evaluator().evaluate("abs(−3)"), "3");
    EXPECT_EQ(evaluator().evaluate("7 mod 3"), "1");
    EXPECT_EQ(evaluator().evaluate("10^3"), "1000");
}

TEST(Evaluator, printsDecimals) {
    EXPECT_EQ(evaluator().evaluate("1/3"), "0.333333333333");
    EXPECT_EQ(evaluator().evaluate("π"), "3.14159265359");
    EXPECT_EQ(evaluator().evaluate("0.1+0.2"), "0.3");
}

TEST(Evaluator, usesTheAngleUnit) {
    EXPECT_EQ(evaluator().evaluate("sin(30)"), "0.5");
    EXPECT_EQ(evaluator().evaluate("cos(90)"), "0");
    EXPECT_EQ(evaluator().evaluate("asin(1)"), "90");

    evaluator().setAngleUnit(ANGLE_RADIANS);
    EXPECT_EQ(evaluator().evaluate("cos(π)"), "−1");
    EXPECT_EQ(evaluator().evaluate("sin(π)"), "0");
    EXPECT_EQ(evaluator().evaluate("asin(1)"), "1.57079632679");

    evaluator().setAngleUnit(ANGLE_DEGREES);
}

TEST(Evaluator, remembersTheAnswer) {
    EXPECT_EQ(evaluator().evaluate("ans"), "0");

    evaluator().setAnswer("−1.5 × 10^3");
    EXPECT_EQ(evaluator().evaluate("ans×2"), "−3000");

    evaluator().setAnswer("0");
}

TEST(Evaluator, failsWithoutAnAnswer) {
    for (const auto& expression : {"", " ", "2+", "1/0", "sin(", "tan(90)", "x", "abc"}) {
        EXPECT_FALSE(evaluator().evaluate(expression).has_value()) << expression;
    }
}

TEST(Evaluator, samplesTheWholeRange) {
    const auto SAMPLES = evaluator().sample("x²−1", -2, 2, 50);

    ASSERT_TRUE(SAMPLES.has_value());
    ASSERT_GE(SAMPLES->size(), 2);
    EXPECT_DOUBLE_EQ(SAMPLES->front().x, -2);
    EXPECT_DOUBLE_EQ(SAMPLES->back().x, 2);

    for (const auto& sample : *SAMPLES) {
        ASSERT_TRUE(sample.y.has_value()) << sample.x;
        EXPECT_NEAR(*sample.y, (sample.x * sample.x) - 1, 1e-9);
    }
}

TEST(Evaluator, leavesGapsWhereItsNotReal) {
    const auto ROOT = evaluator().sample("√(x)", -2, 2, 5);

    ASSERT_TRUE(ROOT.has_value());
    for (const auto& sample : *ROOT) {
        EXPECT_EQ(sample.y.has_value(), sample.x >= 0) << sample.x;
    }

    const auto INVERSE = evaluator().sample("1/x", -2, 2, 5);

    ASSERT_TRUE(INVERSE.has_value());
    for (const auto& sample : *INVERSE) {
        EXPECT_EQ(sample.y.has_value(), sample.x != 0) << sample.x;
    }
}

TEST(Evaluator, samplesWithTheAngleUnit) {
    const auto DEGREES = evaluator().sample("sin(x)", 0, 90, 10);

    ASSERT_TRUE(DEGREES.has_value());
    EXPECT_NEAR(DEGREES->back().y.value_or(0), 1, 1e-9);

    evaluator().setAngleUnit(ANGLE_RADIANS);
    const auto RADIANS = evaluator().sample("sin(x)", 0, 90, 10);
    evaluator().setAngleUnit(ANGLE_DEGREES);

    ASSERT_TRUE(RADIANS.has_value());
    EXPECT_NEAR(RADIANS->back().y.value_or(0), std::sin(90), 1e-9);
}

TEST(Evaluator, failsWithoutAGraph) {
    for (const auto& expression : {"", " ", "2+", "abc(x)"}) {
        EXPECT_FALSE(evaluator().sample(expression, -1, 1, 10).has_value()) << expression;
    }
}
