#include "Graph.hpp"

#include "../graph/Raster.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Canvas.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/palette/Palette.hpp>

#include <algorithm>
#include <cmath>

using namespace Hyprtoolkit;
using namespace Hyprutils::Math;

// in logical pixels
constexpr double GRID_SPACING = 40;
constexpr double CURVE_WIDTH  = 2.5;
// how much a scroll zooms, a wheel's notch is about 15
constexpr double ZOOM_PER_SCROLL = 0.01;
constexpr double TRACE_RADIUS    = 4.5;
// around it, so it stands out from the curve
constexpr double TRACE_OUTLINE = 2;

CGraph::CGraph(SP<IBackend> backend) : m_backend(backend) {
    const auto WEAK = WP<IBackend>{backend};

    m_background = CRectangleBuilder::begin()
                       ->color([WEAK] { return WEAK->getPalette()->m_colors.base; })
                       ->borderColor([WEAK] { return WEAK->getPalette()->m_colors.alternateBase; })
                       ->borderThickness(1)
                       ->rounding(backend->getPalette()->m_vars.smallRounding)
                       ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})
                       ->commence();

    m_canvas = CCanvasBuilder::begin()
                   ->draw([this](Hyprgraphics::CPixelBuffer& buffer, const SCanvasDrawDetails& details) { draw(buffer, details); })
                   ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})
                   ->commence();

    // the curve doesn't go over the rounded corners
    m_canvas->setMargin(backend->getPalette()->m_vars.smallRounding);

    m_background->addChild(m_canvas);

    listenToMouse();
}

SP<IElement> CGraph::element() const {
    return m_background;
}

const CViewport& CGraph::viewport() const {
    return m_viewport;
}

void CGraph::resetView() {
    m_viewport.reset();
}

void CGraph::plot(std::vector<SSample>&& samples) {
    m_samples = std::move(samples);
    m_canvas->redraw();

    // the curve under it moved, and what was shown of it was replaced
    m_traced.reset();
    trace();
}

void CGraph::listenToMouse() {
    m_canvas->setReceivesMouse(true);
    m_canvas->setPointerShape(HT_POINTER_GRAB);

    m_canvas->setMouseButton2([this](const Input::SMouseButtonEvent& event) {
        if (event.button != Input::MOUSE_BUTTON_LEFT)
            return;

        m_dragFrom = event.down ? std::optional{event.local} : std::nullopt;
        m_canvas->setPointerShape(event.down ? HT_POINTER_GRABBING : HT_POINTER_GRAB);
    });

    m_canvas->setMouseMove([this](const Vector2D& local) {
        m_pointer = local;

        if (m_dragFrom) {
            m_viewport.setSize(m_canvas->size());
            m_viewport.pan(local - *m_dragFrom);
            m_dragFrom = local;

            moved();
        }

        trace();
    });

    // the button can't be let go of where it's not seen
    m_canvas->setMouseLeave([this] {
        m_pointer.reset();
        m_dragFrom.reset();
        m_canvas->setPointerShape(HT_POINTER_GRAB);

        trace();
    });

    m_canvas->setMouseAxis2([this](const Input::SAxisEvent& event) {
        if (event.axis != Input::AXIS_AXIS_VERTICAL)
            return;

        // down is out
        m_viewport.setSize(m_canvas->size());
        m_viewport.zoom(std::exp(-event.delta * ZOOM_PER_SCROLL), m_pointer.value_or(m_viewport.size() / 2.0));

        moved();
        trace();
    });
}

void CGraph::moved() {
    // with what was sampled, until there's more
    m_canvas->redraw();

    // a mouse moves up to a thousand times a second, it's sampled once for all of them
    if (m_changeQueued)
        return;

    m_changeQueued = true;
    m_backend->addIdle([this, alive = WP<bool>{m_alive}] {
        if (!alive)
            return;

        m_changeQueued = false;
        m_events.viewChanged.emit();
    });
}

void CGraph::trace() {
    const auto TRACED = m_pointer ? m_viewport.trace(m_samples, *m_pointer) : std::nullopt;

    // the pointer moves a lot, mostly along the same sample
    if (TRACED == m_traced)
        return;

    m_traced = TRACED;
    m_canvas->redraw();
    m_events.traced.emit(m_traced);
}

void CGraph::draw(Hyprgraphics::CPixelBuffer& buffer, const SCanvasDrawDetails& details) {
    m_viewport.setSize(m_canvas->size());

    const auto   PALETTE = m_backend->getPalette();
    const double SCALE   = details.scale;
    const auto   SIZE    = m_viewport.size() * SCALE;
    // a logical pixel, in whole ones
    const auto THIN = std::max(1.0, std::round(SCALE));

    CRaster    raster{buffer, details.region};

    const auto VERTICAL   = [&](double x, const CHyprColor& color) { raster.rect({(m_viewport.toScreen({x, 0.0}).x * SCALE) - (THIN / 2), 0.0, THIN, SIZE.y}, color); };
    const auto HORIZONTAL = [&](double y, const CHyprColor& color) { raster.rect({0.0, (m_viewport.toScreen({0.0, y}).y * SCALE) - (THIN / 2), SIZE.x, THIN}, color); };

    const auto STEP = m_viewport.gridStep(GRID_SPACING);
    const auto X    = m_viewport.xRange();
    const auto Y    = m_viewport.yRange();
    const auto GRID = PALETTE->m_colors.alternateBase;

    // by counting, adding up steps would drift
    for (auto i = std::ceil(X.x / STEP); i * STEP <= X.y; ++i) {
        VERTICAL(i * STEP, GRID);
    }

    for (auto i = std::ceil(Y.x / STEP); i * STEP <= Y.y; ++i) {
        HORIZONTAL(i * STEP, GRID);
    }

    const auto AXES = PALETTE->m_colors.text.darken(0.5F);
    VERTICAL(0.0, AXES);
    HORIZONTAL(0.0, AXES);

    for (auto& line : m_viewport.curve(m_samples)) {
        for (auto& point : line) {
            point = point * SCALE;
        }

        raster.polyline(line, CURVE_WIDTH * SCALE, PALETTE->m_colors.accent);
    }

    if (!m_traced)
        return;

    const auto TRACED = m_viewport.toScreen(*m_traced) * SCALE;
    raster.disc(TRACED, (TRACE_RADIUS + TRACE_OUTLINE) * SCALE, PALETTE->m_colors.base);
    raster.disc(TRACED, TRACE_RADIUS * SCALE, PALETTE->m_colors.accent);
}
