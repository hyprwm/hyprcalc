#include <math/Evaluator.hpp>

#include <gtest/gtest.h>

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
