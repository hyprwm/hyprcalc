#pragma once

#include "../graph/Viewport.hpp"
#include "../helpers/Memory.hpp"
#include "../math/Evaluator.hpp"

#include <optional>
#include <vector>

#include <hyprutils/math/Vector2D.hpp>
#include <hyprutils/signal/Signal.hpp>

namespace Hyprgraphics {
    class CPixelBuffer;
}

namespace Hyprtoolkit {
    struct SCanvasDrawDetails;

    class CCanvasElement;
    class CRectangleElement;
    class IBackend;
    class IElement;
}

// a function drawn on a grid
class CGraph {
  public:
    CGraph(SP<Hyprtoolkit::IBackend> backend);
    ~CGraph() = default;

    CGraph(const CGraph&) = delete;
    CGraph(CGraph&&)      = delete;

    // as big as what it's put in
    SP<Hyprtoolkit::IElement> element() const;

    // what's shown, what to sample
    const CViewport& viewport() const;
    // to where it starts, it needs new samples after
    void resetView();

    // what's drawn, nothing if it's empty
    void plot(std::vector<SSample>&& samples);

    struct {
        // it was dragged or zoomed, it needs new samples
        Hyprutils::Signal::CSignalT<> viewChanged;
        // the point of the curve under the pointer, none if it's not on it anymore
        Hyprutils::Signal::CSignalT<std::optional<Hyprutils::Math::Vector2D>> traced;
    } m_events;

  private:
    void draw(Hyprgraphics::CPixelBuffer& buffer, const Hyprtoolkit::SCanvasDrawDetails& details);
    // dragging and scrolling
    void listenToMouse();
    // by the user, it's drawn right away and sampled once it settles
    void moved();
    // what's under the pointer now
    void                               trace();

    WP<Hyprtoolkit::IBackend>          m_backend;
    SP<Hyprtoolkit::CRectangleElement> m_background;
    SP<Hyprtoolkit::CCanvasElement>    m_canvas;

    CViewport                          m_viewport;
    std::vector<SSample>               m_samples;

    // on the canvas
    std::optional<Hyprutils::Math::Vector2D> m_pointer;
    std::optional<Hyprutils::Math::Vector2D> m_dragFrom;
    std::optional<Hyprutils::Math::Vector2D> m_traced;

    // gone with it, for what's still queued
    SP<bool> m_alive        = makeShared<bool>(true);
    bool     m_changeQueued = false;
};
