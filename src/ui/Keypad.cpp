#include "Keypad.hpp"
#include "Layout.hpp"

#include <hyprtoolkit/element/Button.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>

using namespace Hyprtoolkit;

// until it's laid out
constexpr Hyprutils::Math::Vector2D DEFAULT_KEY_SIZE = {64, 56};

static SP<CButtonElement>           button(SKey&& key) {
    return CButtonBuilder::begin()
        ->label(std::move(key.label))
        ->icon(key.icon)
        ->markup(false)
        ->accent(key.accent)
        ->fontSize(CFontSize{CFontSize::HT_FONT_H2})
        ->onMainClick([onPress = std::move(key.onPress)](SP<CButtonElement>) { onPress(); })
        ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, DEFAULT_KEY_SIZE})
        ->commence();
}

CKeypad::CKeypad(std::vector<std::vector<SKey>>&& rows) {
    m_grid = CColumnLayoutBuilder::begin()->gap(Layout::KEY_GAP)->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();

    for (auto& keys : rows) {
        const auto ROW     = CRowLayoutBuilder::begin()->gap(Layout::KEY_GAP)->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
        auto&      buttons = m_rows.emplace_back();

        for (auto& key : keys) {
            buttons.emplace_back(button(std::move(key)));
            ROW->addChild(buttons.back());
        }

        m_grid->addChild(ROW);
    }
}

SP<IElement> CKeypad::element() const {
    return m_grid;
}

void CKeypad::setKeySize(const Hyprutils::Math::Vector2D& size, float fontScale) {
    for (const auto& buttons : m_rows) {
        for (const auto& button : buttons) {
            button->rebuild()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, size})->fontSize(CFontSize{CFontSize::HT_FONT_H2, fontScale})->commence();
        }
    }
}

void CKeypad::setKey(size_t row, size_t column, SKey&& key) {
    m_rows.at(row)
        .at(column)
        ->rebuild()
        ->label(std::move(key.label))
        ->icon(key.icon)
        ->accent(key.accent)
        ->onMainClick([onPress = std::move(key.onPress)](SP<CButtonElement>) { onPress(); })
        ->commence();
}
