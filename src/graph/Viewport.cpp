#include "Viewport.hpp"

#include "../math/Evaluator.hpp"

#include <algorithm>
#include <cmath>

using namespace Hyprutils::Math;

constexpr double DEFAULT_SPAN = 20;
// past these, the numbers stop making sense
constexpr double MIN_SPAN = 1e-6;
constexpr double MAX_SPAN = 1e9;

CViewport::CViewport() {
    reset();
}

void CViewport::setSize(const Vector2D& size) {
    m_size = size;
}

Vector2D CViewport::size() const {
    return m_size;
}

void CViewport::reset() {
    m_center = {};
    m_span   = DEFAULT_SPAN;
}

void CViewport::pan(const Vector2D& delta) {
    // the graph goes with the pointer
    m_center = m_center - Vector2D{delta.x, -delta.y} * unitsPerPixel();
}

void CViewport::zoom(double factor, const Vector2D& around) {
    const auto POINT = toGraph(around);

    m_span = std::clamp(m_span / factor, MIN_SPAN, MAX_SPAN);

    // and back under it
    m_center = m_center + POINT - toGraph(around);
}

Vector2D CViewport::toScreen(const Vector2D& point) const {
    const auto OFFSET = (point - m_center) / unitsPerPixel();
    return m_size / 2.0 + Vector2D{OFFSET.x, -OFFSET.y};
}

Vector2D CViewport::toGraph(const Vector2D& point) const {
    const auto OFFSET = (point - m_size / 2.0) * unitsPerPixel();
    return m_center + Vector2D{OFFSET.x, -OFFSET.y};
}

Vector2D CViewport::xRange() const {
    // even before there's a size
    return {m_center.x - (m_span / 2), m_center.x + (m_span / 2)};
}

Vector2D CViewport::yRange() const {
    return {toGraph(m_size).y, toGraph({0, 0}).y};
}

double CViewport::gridStep(double minPixels) const {
    const auto MIN   = minPixels * unitsPerPixel();
    const auto POWER = std::pow(10.0, std::floor(std::log10(MIN)));

    for (const auto MULTIPLE : {1.0, 2.0, 5.0}) {
        if (MULTIPLE * POWER >= MIN)
            return MULTIPLE * POWER;
    }

    return 10 * POWER;
}

std::vector<std::vector<Vector2D>> CViewport::curve(std::span<const SSample> samples) const {
    std::vector<std::vector<Vector2D>> lines;
    bool                               broken = true;

    for (const auto& sample : samples) {
        if (!sample.y) {
            broken = true;
            continue;
        }

        const auto POINT = toScreen({sample.x, *sample.y});

        // from off the top to off the bottom, it's an asymptote and not a line
        if (!broken) {
            const auto LAST   = lines.back().back();
            const bool ACROSS = (LAST.y < 0 && POINT.y > m_size.y) || (LAST.y > m_size.y && POINT.y < 0);
            broken            = ACROSS;
        }

        if (broken)
            lines.emplace_back();

        lines.back().emplace_back(POINT);
        broken = false;
    }

    return lines;
}

std::optional<Vector2D> CViewport::trace(std::span<const SSample> samples, const Vector2D& point) const {
    if (samples.empty())
        return std::nullopt;

    const auto X     = toGraph(point).x;
    const auto AFTER = std::ranges::lower_bound(samples, X, {}, &SSample::x);

    // or the one before it, if it's closer
    auto nearest = AFTER;
    if (AFTER == samples.end() || (AFTER != samples.begin() && X - std::prev(AFTER)->x < AFTER->x - X))
        nearest = std::prev(AFTER);

    if (!nearest->y)
        return std::nullopt;

    return Vector2D{nearest->x, *nearest->y};
}

double CViewport::unitsPerPixel() const {
    // it's not laid out yet
    return m_span / std::max(m_size.x, 1.0);
}
