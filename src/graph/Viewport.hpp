#pragma once

#include <optional>
#include <span>
#include <vector>

#include <hyprutils/math/Vector2D.hpp>

struct SSample;

// what part of the graph is shown, and where it is on the screen. Both axes are scaled the same, y goes up
class CViewport {
  public:
    CViewport();

    // in logical pixels, what's shown across stays the same
    void                      setSize(const Hyprutils::Math::Vector2D& size);
    Hyprutils::Math::Vector2D size() const;

    // x from -10 to 10, centered on 0
    void reset();

    // by what was dragged, in pixels
    void pan(const Hyprutils::Math::Vector2D& delta);
    // in if it's above 1, around a point on the screen which stays where it is
    void                      zoom(double factor, const Hyprutils::Math::Vector2D& around);

    Hyprutils::Math::Vector2D toScreen(const Hyprutils::Math::Vector2D& point) const;
    Hyprutils::Math::Vector2D toGraph(const Hyprutils::Math::Vector2D& point) const;

    // what's shown, as {min, max}
    Hyprutils::Math::Vector2D xRange() const;
    Hyprutils::Math::Vector2D yRange() const;

    // between grid lines, so that they're at least minPixels apart. 1, 2 or 5 times a power of 10
    double gridStep(double minPixels) const;

    // the samples as lines on the screen, broken where there's a gap or it jumps across the screen, like tan(x) does
    std::vector<std::vector<Hyprutils::Math::Vector2D>> curve(std::span<const SSample> samples) const;
    // the sample closest across to a point on the screen, none if it's a gap. They go left to right
    std::optional<Hyprutils::Math::Vector2D> trace(std::span<const SSample> samples, const Hyprutils::Math::Vector2D& point) const;

  private:
    double                    unitsPerPixel() const;

    Hyprutils::Math::Vector2D m_size;
    Hyprutils::Math::Vector2D m_center;
    // across
    double m_span = 0;
};
