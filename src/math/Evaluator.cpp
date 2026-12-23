#include "Evaluator.hpp"

#include <cmath>

#include <libqalculate/qalculate.h>

// it's calculated as you type, it can't hang
constexpr int            TIMEOUT_MS = 250;
constexpr int            DIGITS     = 12;

static EvaluationOptions evaluationOptions(eAngleUnit angleUnit) {
    EvaluationOptions options;

    // decimals, not √2
    options.approximation = APPROXIMATION_APPROXIMATE;

    // just math, no metres or unknowns
    options.parse_options.units_enabled    = false;
    options.parse_options.unknowns_enabled = false;
    options.parse_options.angle_unit       = angleUnit == ANGLE_RADIANS ? ANGLE_UNIT_RADIANS : ANGLE_UNIT_DEGREES;

    return options;
}

static PrintOptions printOptions() {
    PrintOptions options;

    options.use_unicode_signs      = UNICODE_SIGNS_ON;
    options.multiplication_sign    = MULTIPLICATION_SIGN_X;
    options.exp_display            = EXP_POWER_OF_10;
    options.number_fraction_format = FRACTION_DECIMAL;

    // sin(30) is 0.5, not an interval or 0.500000000000
    options.interval_display   = INTERVAL_DISPLAY_SIGNIFICANT_DIGITS;
    options.show_ending_zeroes = false;

    return options;
}

static bool blank(const std::string& expression) {
    return expression.find_first_not_of(" \t\n") == std::string::npos;
}

// division by zero or a dangling operator are only warnings, but there's no answer to them
static std::optional<std::string> problem(Calculator& calculator) {
    for (auto message = calculator.message(); message; message = calculator.nextMessage()) {
        if (message->type() != MESSAGE_INFORMATION)
            return message->message();
    }

    return std::nullopt;
}

CEvaluator::CEvaluator() : m_calculator(makeUnique<Calculator>(true)) {
    m_calculator->loadGlobalDefinitions();
    m_calculator->setPrecision(DIGITS);

    // it takes it over
    m_answer = new KnownVariable("", "ans", "0");
    m_calculator->addVariable(m_answer);
}

CEvaluator::~CEvaluator() = default;

std::expected<std::string, std::string> CEvaluator::evaluate(const std::string& expression) const {
    // it'd be a 0
    if (blank(expression))
        return std::unexpected("Nothing to calculate");

    const auto OPTIONS = evaluationOptions(m_angleUnit);

    m_calculator->clearMessages();

    MathStructure result;
    m_calculator->calculate(&result, m_calculator->unlocalizeExpression(expression, OPTIONS.parse_options), TIMEOUT_MS, OPTIONS);

    if (const auto PROBLEM = problem(*m_calculator))
        return std::unexpected(*PROBLEM);

    // whatever couldn't be calculated is left as it is, like tan(90°)
    if (!result.isNumber())
        return std::unexpected("Can't be calculated");

    return m_calculator->print(result, TIMEOUT_MS, printOptions());
}

std::expected<std::vector<SSample>, std::string> CEvaluator::sample(const std::string& expression, double xMin, double xMax, size_t steps) const {
    if (blank(expression))
        return std::unexpected("Nothing to graph");

    const auto OPTIONS = evaluationOptions(m_angleUnit);

    m_calculator->clearMessages();

    MathStructure xs;
    const auto    YS = m_calculator->expressionToPlotVector(m_calculator->unlocalizeExpression(expression, OPTIONS.parse_options), MathStructure{xMin}, MathStructure{xMax},
                                                            sc<int>(steps), false, &xs, "x", OPTIONS.parse_options, TIMEOUT_MS);

    if (const auto PROBLEM = problem(*m_calculator))
        return std::unexpected(*PROBLEM);

    std::vector<SSample> samples;
    samples.reserve(YS.size());

    for (size_t i = 0; i < YS.size() && i < xs.size(); ++i) {
        if (!xs[i].isNumber())
            continue;

        SSample sample = {.x = xs[i].number().floatValue()};

        if (YS[i].isNumber() && YS[i].number().isReal() && std::isfinite(YS[i].number().floatValue()))
            sample.y = YS[i].number().floatValue();

        samples.emplace_back(sample);
    }

    return samples;
}

void CEvaluator::setAngleUnit(eAngleUnit unit) {
    m_angleUnit = unit;
}

void CEvaluator::setAnswer(const std::string& result) {
    m_answer->set(m_calculator->unlocalizeExpression(result));
}
