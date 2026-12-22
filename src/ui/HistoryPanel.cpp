#include "HistoryPanel.hpp"

#include "../history/History.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Button.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/element/ScrollArea.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/system/Icons.hpp>

using namespace Hyprtoolkit;
using namespace Hyprutils::Math;

constexpr double PADDING       = 8;
constexpr double ENTRY_PADDING = 6;
constexpr size_t GAP           = 6;
constexpr size_t ENTRY_GAP     = 2;
// a square with the icon, wider with the label
constexpr Vector2D CLEAR_SIZE      = {56, 28};
constexpr Vector2D CLEAR_ICON_SIZE = {28, 28};

CHistoryPanel::CHistoryPanel(SP<IBackend> backend) : m_backend(backend) {
    const auto WEAK = WP<IBackend>{backend};

    m_background = CRectangleBuilder::begin()
                       ->color([WEAK] { return WEAK->getPalette()->m_colors.base; })
                       ->borderColor([WEAK] { return WEAK->getPalette()->m_colors.alternateBase; })
                       ->borderThickness(1)
                       ->rounding(backend->getPalette()->m_vars.smallRounding)
                       ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})
                       ->commence();

    const auto TITLE = CTextBuilder::begin()
                           ->text("History")
                           ->fontSize(CFontSize{CFontSize::HT_FONT_SMALL})
                           ->color([WEAK] { return WEAK->getPalette()->m_colors.text.darken(0.3F); })
                           ->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})
                           ->commence();

    const auto CLEAR_ICON = backend->systemIcons()->lookupIcon("edit-clear-all-symbolic");
    const auto CLEAR      = CButtonBuilder::begin()
                                ->label("Clear")
                                ->icon(CLEAR_ICON)
                                ->markup(false)
                                ->noBg(true)
                                ->noBorder(true)
                                ->fontSize(CFontSize{CFontSize::HT_FONT_SMALL})
                                ->onMainClick([this](SP<CButtonElement>) { m_events.cleared.emit(); })
                                ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, CLEAR_ICON->exists() ? CLEAR_ICON_SIZE : CLEAR_SIZE})
                                ->commence();
    CLEAR->setTooltip("Clear history");

    const auto HEADER = CRowLayoutBuilder::begin()
                            ->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)
                            ->align(HT_LAYOUT_ALIGN_CENTER)
                            ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})
                            ->commence();
    HEADER->addChild(TITLE);
    HEADER->addChild(CLEAR);

    m_list = CColumnLayoutBuilder::begin()->gap(ENTRY_GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();

    m_scroll = CScrollAreaBuilder::begin()->scrollY(true)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, 0.0}})->commence();
    m_scroll->setGrow(true);
    m_scroll->addChild(m_list);

    const auto LAYOUT = CColumnLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})->commence();
    LAYOUT->setMargin(PADDING);
    LAYOUT->addChild(HEADER);
    LAYOUT->addChild(m_scroll);

    m_empty = CTextBuilder::begin()
                  ->text("No history yet")
                  ->color([WEAK] { return WEAK->getPalette()->m_colors.text.darken(0.5F); })
                  ->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})
                  ->commence();
    m_empty->setPositionMode(IElement::HT_POSITION_ABSOLUTE);
    m_empty->setPositionFlag(IElement::HT_POSITION_FLAG_CENTER, true);

    m_background->addChild(LAYOUT);
    m_background->addChild(m_empty);
}

SP<IElement> CHistoryPanel::element() const {
    return m_background;
}

void CHistoryPanel::setEntries(const std::deque<SCalculation>& entries) {
    m_list->clearChildren();

    SP<IElement> newest;
    for (const auto& calculation : entries) {
        newest = entry(calculation);
        m_list->addChild(newest);
    }

    m_empty->setVisible(!newest);

    if (newest)
        m_scroll->ensureVisible(newest);
}

SP<IElement> CHistoryPanel::entry(const SCalculation& calculation) {
    const auto WEAK    = m_backend;
    const auto HOVERED = makeShared<bool>(false);

    const auto BACKGROUND = CRectangleBuilder::begin()
                                ->color([WEAK, HOVERED] {
                                    const auto BASE = WEAK->getPalette()->m_colors.base;
                                    return *HOVERED ? BASE.brighten(0.15F) : CHyprColor{BASE.asRGB(), 0.F};
                                })
                                ->rounding(WEAK->getPalette()->m_vars.smallRounding)
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})
                                ->commence();

    const auto EXPRESSION = CTextBuilder::begin()
                                ->text(std::string{calculation.expression})
                                ->markup(false)
                                ->fontSize(CFontSize{CFontSize::HT_FONT_SMALL})
                                ->color([WEAK] { return WEAK->getPalette()->m_colors.text.darken(0.3F); })
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})
                                ->commence();

    const auto RESULT = CTextBuilder::begin()
                            ->text(std::string{calculation.result})
                            ->markup(false)
                            ->fontSize(CFontSize{CFontSize::HT_FONT_H3})
                            ->color([WEAK] { return WEAK->getPalette()->m_colors.text; })
                            ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})
                            ->commence();

    const auto TEXTS = CColumnLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    TEXTS->setMargin(ENTRY_PADDING);
    TEXTS->addChild(EXPRESSION);
    TEXTS->addChild(RESULT);
    BACKGROUND->addChild(TEXTS);

    BACKGROUND->setReceivesMouse(true);
    BACKGROUND->setPointerShape(HT_POINTER_POINTER);

    const auto SELF = WP<CRectangleElement>{BACKGROUND};

    BACKGROUND->setMouseEnter([SELF, HOVERED](const Vector2D&) {
        *HOVERED = true;
        SELF->refreshColors();
    });

    BACKGROUND->setMouseLeave([SELF, HOVERED] {
        *HOVERED = false;
        SELF->refreshColors();
    });

    BACKGROUND->setMouseButton([this, result = calculation.result](Input::eMouseButton button, bool down) {
        if (button == Input::MOUSE_BUTTON_LEFT && down)
            m_events.picked.emit(result);
    });

    return BACKGROUND;
}
