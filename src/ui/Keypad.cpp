#include "Keypad.hpp"

#include <hyprtoolkit/element/Button.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>

using namespace Hyprtoolkit;

constexpr size_t          GAP = 6;

static SP<CButtonElement> button(SKey&& key, float width) {
    return CButtonBuilder::begin()
        ->label(std::move(key.label))
        ->markup(false)
        ->accent(key.accent)
        ->fontSize(CFontSize{CFontSize::HT_FONT_H2})
        ->onMainClick([onPress = std::move(key.onPress)](SP<CButtonElement>) { onPress(); })
        ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {width, 1.F}})
        ->commence();
}

CKeypad::CKeypad(std::vector<std::vector<SKey>>&& rows) {
    // percents are of what the gaps leave
    m_grid = CColumnLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.F, 1.F}})->commence();

    for (auto& keys : rows) {
        const auto ROW = CRowLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.F, 1.F / rows.size()}})->commence();

        for (auto& key : keys) {
            ROW->addChild(button(std::move(key), 1.F / keys.size()));
        }

        m_grid->addChild(ROW);
    }
}

SP<IElement> CKeypad::element() const {
    return m_grid;
}

void CKeypad::setWidth(float width) {
    m_grid->rebuild()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {width, 1.F}})->commence();
}
