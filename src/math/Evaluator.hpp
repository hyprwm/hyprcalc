#pragma once

#include "../helpers/Memory.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <vector>

class Calculator;
class KnownVariable;

enum eAngleUnit : uint8_t {
    ANGLE_DEGREES = 0,
    ANGLE_RADIANS,
};

// a point of a graph
struct SSample {
    double x = 0;
    // none if it's not a real number there, like √(−1) or 1/0
    std::optional<double> y;
};

// calculates what's typed in, with libqalculate
class CEvaluator {
  public:
    CEvaluator();
    ~CEvaluator();

    CEvaluator(const CEvaluator&) = delete;
    CEvaluator(CEvaluator&&)      = delete;

    // what it's equal to, or why it can't be calculated
    std::expected<std::string, std::string> evaluate(const std::string& expression) const;
    // what it's equal to for x from xMin to xMax, about steps of them, denser where it bends
    std::expected<std::vector<SSample>, std::string> sample(const std::string& expression, double xMin, double xMax, size_t steps) const;

    void                                             setAngleUnit(eAngleUnit unit);

    // what ans is, the last result. 0 until then
    void setAnswer(const std::string& result);

  private:
    UP<Calculator> m_calculator;
    // owned by the calculator
    KnownVariable* m_answer    = nullptr;
    eAngleUnit     m_angleUnit = ANGLE_DEGREES;
};
