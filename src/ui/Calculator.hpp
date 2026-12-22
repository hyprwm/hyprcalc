#pragma once

#include "../helpers/Memory.hpp"
#include "../math/Evaluator.hpp"

#include <hyprutils/math/Vector2D.hpp>
#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    namespace Input {
        struct SKeyboardKeyEvent;
    }

    class CColumnLayoutElement;
    class CComboboxElement;
    class IBackend;
    class IWindow;
}

class CDisplay;
class CKeypad;
class CSegmented;
struct SKey;

// in the order of the switch
enum eMode : uint8_t {
    MODE_BASIC = 0,
    MODE_SCIENTIFIC,
};

// the calculator window
class CCalculator {
  public:
    CCalculator(SP<Hyprtoolkit::IBackend> backend, eMode mode);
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
    std::vector<std::vector<SKey>> scientificKeys();
    // types it in
    SKey key(std::string&& label, std::string&& text);

    void setMode(eMode mode);
    // shows what the mode has
    void                      updateMode();
    Hyprutils::Math::Vector2D windowSize() const;

    void                      setAngleUnit(eAngleUnit unit);

    // true if it's taken care of
    bool onKey(const Hyprtoolkit::Input::SKeyboardKeyEvent& event);

    // what it'd be equal to, as it's typed
    void updatePreview();
    // = or Enter, the result replaces what's typed
    void                                  calculate();

    WP<Hyprtoolkit::IBackend>             m_backend;
    SP<Hyprtoolkit::IWindow>              m_window;
    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    SP<Hyprtoolkit::CComboboxElement>     m_modes;
    UP<CSegmented>                        m_angleUnits;
    UP<CDisplay>                          m_display;
    UP<CKeypad>                           m_scientificKeypad;
    UP<CKeypad>                           m_basicKeypad;

    eMode                                 m_mode = MODE_BASIC;
    CEvaluator                            m_evaluator;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
        Hyprutils::Signal::CHyprSignalListener edited;
        Hyprutils::Signal::CHyprSignalListener submitted;
    } m_listeners;
};
