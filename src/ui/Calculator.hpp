#pragma once

#include "../helpers/Memory.hpp"
#include "../math/Evaluator.hpp"

#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

namespace Hyprtoolkit {
    class CColumnLayoutElement;
    class IBackend;
    class IWindow;
}

class CDisplay;

// the calculator window
class CCalculator {
  public:
    CCalculator(SP<Hyprtoolkit::IBackend> backend);
    ~CCalculator();

    CCalculator(const CCalculator&) = delete;
    CCalculator(CCalculator&&)      = delete;

    // false if there is no window
    bool open();

    struct {
        // the user wants out
        Hyprutils::Signal::CSignalT<> closed;
    } m_events;

  private:
    // what it'd be equal to, as it's typed
    void updatePreview();
    // = or Enter, the result replaces what's typed
    void                                  calculate();

    WP<Hyprtoolkit::IBackend>             m_backend;
    SP<Hyprtoolkit::IWindow>              m_window;
    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    UP<CDisplay>                          m_display;

    CEvaluator                            m_evaluator;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
        Hyprutils::Signal::CHyprSignalListener edited;
        Hyprutils::Signal::CHyprSignalListener submitted;
    } m_listeners;
};
