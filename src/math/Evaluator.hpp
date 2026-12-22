#pragma once

#include "../helpers/Memory.hpp"

#include <cstdint>
#include <expected>
#include <string>

class Calculator;
class KnownVariable;

enum eAngleUnit : uint8_t {
    ANGLE_DEGREES = 0,
    ANGLE_RADIANS,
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

    void                                    setAngleUnit(eAngleUnit unit);

    // what ans is, the last result. 0 until then
    void setAnswer(const std::string& result);

  private:
    UP<Calculator> m_calculator;
    // owned by the calculator
    KnownVariable* m_answer    = nullptr;
    eAngleUnit     m_angleUnit = ANGLE_DEGREES;
};
