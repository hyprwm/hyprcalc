#pragma once

#include "../helpers/Memory.hpp"
#include "../history/History.hpp"
#include "../math/Evaluator.hpp"
#include "Layout.hpp"

#include <hyprutils/math/Vector2D.hpp>
#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

#include <string>
#include <vector>

namespace Hyprtoolkit {
    namespace Input {
        struct SKeyboardKeyEvent;
    }

    class CButtonElement;
    class CColumnLayoutElement;
    class CNullElement;
    class CComboboxElement;
    class CRowLayoutElement;
    class IBackend;
    class IWindow;
}

class CDisplay;
class CGraph;
class CHistoryPanel;
class CKeypad;
class CSegmented;
struct SKey;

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
    void                           buildTopBar();
    std::vector<std::vector<SKey>> basicKeys();
    std::vector<std::vector<SKey>> scientificKeys();
    // types it in
    SKey key(std::string&& label, std::string&& text);
    // mod, or x when graphing
    SKey swappedKey();

    void setMode(eMode mode);
    // shows what the mode has
    void updateMode();
    // for the window size
    void relayout();
    // the window would like
    Hyprutils::Math::Vector2D preferredSize() const;

    void                      setAngleUnit(eAngleUnit unit);
    void                      toggleHistory();

    // true if it's taken care of
    bool onKey(const Hyprtoolkit::Input::SKeyboardKeyEvent& event);

    // what it'd be equal to, as it's typed
    void updatePreview();
    // = or Enter, the result replaces what's typed
    void calculate();
    // what's typed in, for what the graph shows
    void                                  replot();

    WP<Hyprtoolkit::IBackend>             m_backend;
    SP<Hyprtoolkit::IWindow>              m_window;
    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    SP<Hyprtoolkit::CRowLayoutElement>    m_topBar;
    SP<Hyprtoolkit::CColumnLayoutElement> m_column;
    SP<Hyprtoolkit::CColumnLayoutElement> m_keypads;
    SP<Hyprtoolkit::CRowLayoutElement>    m_keypadRow;
    SP<Hyprtoolkit::CComboboxElement>     m_modes;
    UP<CSegmented>                        m_angleUnits;
    UP<CDisplay>                          m_display;
    UP<CKeypad>                           m_scientificKeypad;
    UP<CKeypad>                           m_basicKeypad;
    UP<CHistoryPanel>                     m_historyPanel;
    UP<CGraph>                            m_graph;
    SP<Hyprtoolkit::CButtonElement>       m_historyToggle;
    SP<Hyprtoolkit::CNullElement>         m_panelAbove;
    SP<Hyprtoolkit::CNullElement>         m_panelBeside;

    eMode                                 m_mode = MODE_BASIC;
    Hyprutils::Math::Vector2D             m_windowSize;
    CEvaluator                            m_evaluator;
    CHistory                              m_history;

    // if there's room for it
    bool m_historyShown = true;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
        Hyprutils::Signal::CHyprSignalListener resized;
        Hyprutils::Signal::CHyprSignalListener edited;
        Hyprutils::Signal::CHyprSignalListener submitted;
        Hyprutils::Signal::CHyprSignalListener history;
        Hyprutils::Signal::CHyprSignalListener picked;
        Hyprutils::Signal::CHyprSignalListener cleared;
        Hyprutils::Signal::CHyprSignalListener viewChanged;
        Hyprutils::Signal::CHyprSignalListener traced;
    } m_listeners;
};
