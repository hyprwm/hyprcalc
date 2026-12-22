#pragma once

#include "../helpers/Memory.hpp"

#include <string>

#include <hyprutils/signal/Signal.hpp>

namespace Hyprtoolkit {
    class CColumnLayoutElement;
    class CTextboxElement;
    class CTextElement;
    class IBackend;
    class IElement;
}

// what's typed in, and what it's equal to under it
class CDisplay {
  public:
    CDisplay(SP<Hyprtoolkit::IBackend> backend);
    ~CDisplay() = default;

    CDisplay(const CDisplay&) = delete;
    CDisplay(CDisplay&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    std::string               expression() const;

    // these take the keyboard focus back from whatever was clicked, and are edits
    void insert(const std::string& text);
    void eraseBackwards();
    // with the cursor at the end
    void setExpression(std::string expression);

    void focus();
    bool focused() const;

    // dimmed, as it's not been asked for yet
    void showPreview(std::string result);
    void showError(std::string error);
    void clearResult();

    struct {
        // by the user, or by insert() and the like
        Hyprutils::Signal::CSignalT<> edited;
        // Enter
        Hyprutils::Signal::CSignalT<> submitted;
    } m_events;

  private:
    void                                  showResult(std::string&& text, bool error);

    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    SP<Hyprtoolkit::CTextboxElement>      m_textbox;
    SP<Hyprtoolkit::CTextElement>         m_result;

    bool                                  m_error = false;
};
