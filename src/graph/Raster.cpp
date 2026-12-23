#include "Raster.hpp"

#include "../helpers/Memory.hpp"

#include <hyprgraphics/image/PixelBuffer.hpp>
#include <hyprtoolkit/palette/Color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

using namespace Hyprutils::Math;

constexpr size_t BYTES_PER_PIXEL = 4;

static double    distanceToSegment(const Vector2D& point, const Vector2D& a, const Vector2D& b) {
    const auto AB     = b - a;
    const auto AP     = point - a;
    const auto LENGTH = (AB.x * AB.x) + (AB.y * AB.y);
    const auto T      = LENGTH > 0 ? std::clamp(((AP.x * AB.x) + (AP.y * AB.y)) / LENGTH, 0.0, 1.0) : 0.0;

    return point.distance(a + (AB * T));
}

// what of it is in the box, far off points would lose the precision otherwise
static std::optional<std::pair<Vector2D, Vector2D>> clipSegment(const Vector2D& a, const Vector2D& b, const CBox& box) {
    if (!std::isfinite(a.x) || !std::isfinite(a.y) || !std::isfinite(b.x) || !std::isfinite(b.y))
        return std::nullopt;

    struct SEdge {
        double towards  = 0;
        double distance = 0;
        // it's at, exactly
        bool   vertical = false;
        double at       = 0;
    };

    const auto D = b - a;

    const auto EDGES = std::to_array<SEdge>({
        {.towards = -D.x, .distance = a.x - box.x, .vertical = true, .at = box.x},
        {.towards = D.x, .distance = box.x + box.w - a.x, .vertical = true, .at = box.x + box.w},
        {.towards = -D.y, .distance = a.y - box.y, .at = box.y},
        {.towards = D.y, .distance = box.y + box.h - a.y, .at = box.y + box.h},
    });

    // Liang-Barsky: where it goes in and out past each edge
    double               start = 0;
    double               end   = 1;
    std::optional<SEdge> in;
    std::optional<SEdge> out;

    for (const auto& edge : EDGES) {
        // parallel to it, and either all outside or all inside
        if (edge.towards == 0) {
            if (edge.distance < 0)
                return std::nullopt;

            continue;
        }

        const auto T = edge.distance / edge.towards;

        if (edge.towards < 0 && T > start) {
            start = T;
            in    = edge;
        } else if (edge.towards > 0 && T < end) {
            end = T;
            out = edge;
        }
    }

    if (start > end)
        return std::nullopt;

    // a + D * t loses it all when both are far off, on the edge it's known
    const auto ON_EDGE = [](Vector2D point, const std::optional<SEdge>& edge) {
        if (edge)
            (edge->vertical ? point.x : point.y) = edge->at;

        return point;
    };

    return std::pair{ON_EDGE(a + (D * start), in), ON_EDGE(a + (D * end), out)};
}

CRaster::CRaster(Hyprgraphics::CPixelBuffer& buffer, const CBox& clip) : m_buffer(buffer) {
    // what the canvas makes, anything else would come out wrong. The clip stays empty
    if (buffer.format() != Hyprgraphics::PIXEL_FORMAT_ARGB8888)
        return;

    m_clip = {.x1 = sc<int>(buffer.size().x), .y1 = sc<int>(buffer.size().y)};
    m_clip = pixels(clip);
}

void CRaster::rect(const CBox& box, const Hyprtoolkit::CHyprColor& color) {
    const auto BOUNDS = pixels({std::round(box.x), std::round(box.y), std::round(box.w), std::round(box.h)});

    for (int y = BOUNDS.y0; y < BOUNDS.y1; ++y) {
        for (int x = BOUNDS.x0; x < BOUNDS.x1; ++x) {
            blend(x, y, color, 1);
        }
    }
}

void CRaster::polyline(std::span<const Vector2D> points, double width, const Hyprtoolkit::CHyprColor& color) {
    // past the line by a half a pixel, for the smoothing
    const auto REACH = (width / 2.0) + 1;
    const auto CLIP  = CBox{sc<double>(m_clip.x0), sc<double>(m_clip.y0), sc<double>(m_clip.x1 - m_clip.x0), sc<double>(m_clip.y1 - m_clip.y0)};
    const auto AREA  = CLIP.copy().expand(REACH);

    // the most any segment covers a pixel, otherwise the joins would be blended twice
    const auto           STRIDE = sc<size_t>(m_clip.x1 - m_clip.x0);
    std::vector<uint8_t> coverage(STRIDE * (m_clip.y1 - m_clip.y0), 0);

    for (size_t i = 1; i < points.size(); ++i) {
        const auto SEGMENT = clipSegment(points[i - 1], points[i], AREA);
        if (!SEGMENT)
            continue;

        const auto& [A, B] = *SEGMENT;
        const auto BOUNDS  = pixels(CBox{std::min(A.x, B.x), std::min(A.y, B.y), std::abs(B.x - A.x), std::abs(B.y - A.y)}.expand(REACH));

        for (int y = BOUNDS.y0; y < BOUNDS.y1; ++y) {
            for (int x = BOUNDS.x0; x < BOUNDS.x1; ++x) {
                const auto DISTANCE = distanceToSegment({x + 0.5, y + 0.5}, A, B);
                const auto COVERAGE = sc<uint8_t>(std::round(std::clamp((width / 2.0) + 0.5 - DISTANCE, 0.0, 1.0) * 255));
                auto&      cell     = coverage[((y - m_clip.y0) * STRIDE) + (x - m_clip.x0)];

                cell = std::max(cell, COVERAGE);
            }
        }
    }

    for (size_t i = 0; i < coverage.size(); ++i) {
        if (coverage[i] == 0)
            continue;

        blend(m_clip.x0 + sc<int>(i % STRIDE), m_clip.y0 + sc<int>(i / STRIDE), color, coverage[i] / 255.0);
    }
}

void CRaster::disc(const Vector2D& center, double radius, const Hyprtoolkit::CHyprColor& color) {
    const auto REACH  = radius + 1;
    const auto BOUNDS = pixels({center - Vector2D{REACH, REACH}, Vector2D{REACH, REACH} * 2});

    for (int y = BOUNDS.y0; y < BOUNDS.y1; ++y) {
        for (int x = BOUNDS.x0; x < BOUNDS.x1; ++x) {
            const auto COVERAGE = std::clamp(radius + 0.5 - center.distance({x + 0.5, y + 0.5}), 0.0, 1.0);
            if (COVERAGE <= 0)
                continue;

            blend(x, y, color, COVERAGE);
        }
    }
}

CRaster::SPixels CRaster::pixels(const CBox& box) const {
    // clamped before it's an int, it can be far off
    const auto X = [this](double x) { return sc<int>(std::clamp(x, sc<double>(m_clip.x0), sc<double>(m_clip.x1))); };
    const auto Y = [this](double y) { return sc<int>(std::clamp(y, sc<double>(m_clip.y0), sc<double>(m_clip.y1))); };

    return {
        .x0 = X(std::floor(box.x)),
        .y0 = Y(std::floor(box.y)),
        .x1 = X(std::ceil(box.x + box.w)),
        .y1 = Y(std::ceil(box.y + box.h)),
    };
}

void CRaster::blend(int x, int y, const Hyprtoolkit::CHyprColor& color, double coverage) {
    const auto ALPHA = color.a * coverage;
    const auto PIXEL = m_buffer.data().subspan((y * m_buffer.stride()) + (x * BYTES_PER_PIXEL), BYTES_PER_PIXEL);

    // the bytes are B G R A, and premultiplied
    const std::array<double, BYTES_PER_PIXEL> SOURCE = {color.b * ALPHA, color.g * ALPHA, color.r * ALPHA, ALPHA};

    for (size_t i = 0; i < BYTES_PER_PIXEL; ++i) {
        PIXEL[i] = sc<uint8_t>(std::round((SOURCE[i] * 255) + (PIXEL[i] * (1 - ALPHA))));
    }
}
