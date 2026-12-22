#pragma once

#include "../helpers/Memory.hpp"

#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

namespace Hyprtoolkit {
    class IBackend;
    class IWindow;
}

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
    WP<Hyprtoolkit::IBackend> m_backend;
    SP<Hyprtoolkit::IWindow>  m_window;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
    } m_listeners;
};
