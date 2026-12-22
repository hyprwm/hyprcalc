#pragma once

#include "../helpers/Memory.hpp"

#include <deque>
#include <string>

#include <hyprutils/signal/Signal.hpp>

namespace Hyprtoolkit {
    class CColumnLayoutElement;
    class CRectangleElement;
    class CScrollAreaElement;
    class CTextElement;
    class IBackend;
    class IElement;
}

struct SCalculation;

// what's been calculated, newest at the bottom
class CHistoryPanel {
  public:
    CHistoryPanel(SP<Hyprtoolkit::IBackend> backend);
    ~CHistoryPanel() = default;

    CHistoryPanel(const CHistoryPanel&) = delete;
    CHistoryPanel(CHistoryPanel&&)      = delete;

    // as big as what it's put in
    SP<Hyprtoolkit::IElement> element() const;

    // oldest first, scrolls to the newest
    void setEntries(const std::deque<SCalculation>& entries);

    struct {
        // a result was clicked
        Hyprutils::Signal::CSignalT<std::string> picked;
        Hyprutils::Signal::CSignalT<>            cleared;
    } m_events;

  private:
    SP<Hyprtoolkit::IElement>             entry(const SCalculation& calculation);

    WP<Hyprtoolkit::IBackend>             m_backend;
    SP<Hyprtoolkit::CRectangleElement>    m_background;
    SP<Hyprtoolkit::CScrollAreaElement>   m_scroll;
    SP<Hyprtoolkit::CColumnLayoutElement> m_list;
    SP<Hyprtoolkit::CTextElement>         m_empty;
};
