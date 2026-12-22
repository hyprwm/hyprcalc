#include "Calculator.hpp"
#include "Display.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/window/Window.hpp>

using namespace Hyprtoolkit;

constexpr double MARGIN = 16;
constexpr size_t GAP    = 12;

CCalculator::CCalculator(SP<IBackend> backend) : m_backend(backend) {
    m_window = CWindowBuilder::begin()->appTitle("Calculator")->appClass("hyprcalc")->preferredSize({360, 520})->commence();

    if (!m_window)
        return;

    const auto WEAK       = WP<IBackend>{backend};
    const auto BACKGROUND = CRectangleBuilder::begin()
                                ->color([WEAK] { return WEAK->getPalette()->m_colors.background; })
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                                ->commence();

    m_display = makeUnique<CDisplay>(backend);

    m_layout = CColumnLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})->commence();
    m_layout->setMargin(MARGIN);
    m_layout->addChild(m_display->element());

    m_listeners.closeRequest = m_window->m_events.closeRequest.listen([this] { m_events.closed.emit(); });
    m_listeners.edited       = m_display->m_events.edited.listen([this] { updatePreview(); });
    m_listeners.submitted    = m_display->m_events.submitted.listen([this] { calculate(); });

    m_window->m_rootElement->addChild(BACKGROUND);
    m_window->m_rootElement->addChild(m_layout);
}

CCalculator::~CCalculator() {
    if (m_window)
        m_window->close();
}

bool CCalculator::open() {
    if (!m_window)
        return false;

    m_window->open();

    // ready to type into
    m_display->focus();
    return true;
}

void CCalculator::updatePreview() {
    const auto EXPRESSION = m_display->expression();
    const auto RESULT     = m_evaluator.evaluate(EXPRESSION);

    // half typed, or there's nothing new in 5 = 5
    if (!RESULT || *RESULT == EXPRESSION) {
        m_display->clearResult();
        return;
    }

    m_display->showPreview(*RESULT);
}

void CCalculator::calculate() {
    const auto RESULT = m_evaluator.evaluate(m_display->expression());

    if (!RESULT) {
        m_display->showError(RESULT.error());
        return;
    }

    // to go on from
    m_display->setExpression(*RESULT);
}
