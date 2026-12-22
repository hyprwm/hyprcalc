#include "Calculator.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/window/Window.hpp>

using namespace Hyprtoolkit;

CCalculator::CCalculator(SP<IBackend> backend) : m_backend(backend) {
    m_window = CWindowBuilder::begin()->appTitle("Calculator")->appClass("hyprcalc")->preferredSize({360, 520})->commence();

    if (!m_window)
        return;

    const auto WEAK       = WP<IBackend>{backend};
    const auto BACKGROUND = CRectangleBuilder::begin()
                                ->color([WEAK] { return WEAK->getPalette()->m_colors.background; })
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                                ->commence();

    m_listeners.closeRequest = m_window->m_events.closeRequest.listen([this] { m_events.closed.emit(); });

    m_window->m_rootElement->addChild(BACKGROUND);
}

CCalculator::~CCalculator() {
    if (m_window)
        m_window->close();
}

bool CCalculator::open() {
    if (!m_window)
        return false;

    m_window->open();
    return true;
}
