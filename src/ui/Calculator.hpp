#pragma once

#include "../helpers/Memory.hpp"
#include "../math/Evaluator.hpp"

#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

#include <string>
#include <vector>

namespace Hyprtoolkit {
    namespace Input {
        struct SKeyboardKeyEvent;
    }

    class CColumnLayoutElement;
    class IBackend;
    class IWindow;
}

class CDisplay;
class CKeypad;
struct SKey;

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
    std::vector<std::vector<SKey>> basicKeys();
    // types it in
    SKey key(std::string&& label, std::string&& text);

    // true if it's taken care of
    bool onKey(const Hyprtoolkit::Input::SKeyboardKeyEvent& event);

    // what it'd be equal to, as it's typed
    void updatePreview();
    // = or Enter, the result replaces what's typed
    void                                  calculate();

    WP<Hyprtoolkit::IBackend>             m_backend;
    SP<Hyprtoolkit::IWindow>              m_window;
    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    UP<CDisplay>                          m_display;
    UP<CKeypad>                           m_basicKeypad;

    CEvaluator                            m_evaluator;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
        Hyprutils::Signal::CHyprSignalListener edited;
        Hyprutils::Signal::CHyprSignalListener submitted;
    } m_listeners;
};
