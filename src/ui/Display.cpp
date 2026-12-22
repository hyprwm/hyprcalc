#include "Display.hpp"
#include "Layout.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Null.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/element/Textbox.hpp>
#include <hyprtoolkit/palette/Palette.hpp>

using namespace Hyprtoolkit;

constexpr double       EXPRESSION_HEIGHT = 64;
constexpr size_t       GAP               = 4;
constexpr double       RESULT_HEIGHT     = Layout::DISPLAY_HEIGHT - EXPRESSION_HEIGHT - GAP;

static const CFontSize RESULT_FONT = {CFontSize::HT_FONT_H1, 1.2F};

// readable on light and dark palettes alike, which don't have one
static const CHyprColor ERROR_COLOR = {0.9F, 0.4F, 0.4F, 1.F};

CDisplay::CDisplay(SP<IBackend> backend) {
    const auto WEAK = WP<IBackend>{backend};

    m_textbox = CTextboxBuilder::begin()
                    ->multiline(false)
                    ->placeholder("0")
                    ->fontSize(CFontSize{CFontSize::HT_FONT_H1, 1.4F})
                    ->onTextEdited([this](SP<CTextboxElement>, const std::string&) { m_events.edited.emit(); })
                    ->onSubmit([this](SP<CTextboxElement>, const std::string&) { m_events.submitted.emit(); })
                    ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, EXPRESSION_HEIGHT}})
                    ->commence();

    m_result = CTextBuilder::begin()
                   ->markup(false)
                   ->fontSize(CFontSize{RESULT_FONT})
                   ->color([this, WEAK] { return m_error ? ERROR_COLOR : WEAK->getPalette()->m_colors.text.darken(0.3F); })
                   ->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1, 1}})
                   ->commence();
    m_result->setPositionMode(IElement::HT_POSITION_ABSOLUTE);
    m_result->setPositionFlag(IElement::HT_POSITION_FLAG_RIGHT, true);
    m_result->setPositionFlag(IElement::HT_POSITION_FLAG_VCENTER, true);

    // always there, so nothing moves when there's no result
    const auto RESULT_AREA = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, RESULT_HEIGHT}})->commence();
    RESULT_AREA->addChild(m_result);

    m_layout = CColumnLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1, 1}})->commence();
    m_layout->addChild(m_textbox);
    m_layout->addChild(RESULT_AREA);
}

SP<IElement> CDisplay::element() const {
    return m_layout;
}

std::string CDisplay::expression() const {
    return std::string{m_textbox->currentText()};
}

void CDisplay::insert(const std::string& text) {
    m_textbox->insertText(text);
    focus();
    m_events.edited.emit();
}

void CDisplay::eraseBackwards() {
    m_textbox->eraseBackwards();
    focus();
    m_events.edited.emit();
}

void CDisplay::setExpression(std::string expression) {
    const auto LENGTH = expression.length();

    m_textbox->setText(std::move(expression));
    m_textbox->setSelection(LENGTH, LENGTH);
    focus();
    m_events.edited.emit();
}

void CDisplay::focus() {
    m_textbox->focus();
}

bool CDisplay::focused() const {
    return m_textbox->focused();
}

void CDisplay::showPreview(std::string result) {
    showResult(std::move(result), false);
}

void CDisplay::showError(std::string error) {
    showResult(std::move(error), true);
}

void CDisplay::clearResult() {
    showResult("", false);
}

void CDisplay::showResult(std::string&& text, bool error) {
    m_error = error;

    // they can be long
    m_result->rebuild()->text(std::move(text))->fontSize(error ? CFontSize{CFontSize::HT_FONT_TEXT} : CFontSize{RESULT_FONT})->commence();
}
