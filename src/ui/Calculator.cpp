#include "Calculator.hpp"
#include "Display.hpp"
#include "Graph.hpp"
#include "HistoryPanel.hpp"
#include "Keypad.hpp"
#include "Layout.hpp"
#include "Segmented.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Button.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Combobox.hpp>
#include <hyprtoolkit/element/Null.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/system/Icons.hpp>
#include <hyprtoolkit/window/Window.hpp>

#include <format>
#include <optional>

#include <xkbcommon/xkbcommon-keysyms.h>

using namespace Hyprtoolkit;

using namespace Hyprutils::Math;

constexpr Vector2D MODES_SIZE = {120.0, Layout::TOP_BAR_HEIGHT};
// a square with the icon, wider with the label
constexpr Vector2D HISTORY_TOGGLE_SIZE = {70.0, Layout::TOP_BAR_HEIGHT};
constexpr Vector2D HISTORY_ICON_SIZE   = {Layout::TOP_BAR_HEIGHT, Layout::TOP_BAR_HEIGHT};
constexpr size_t   TOP_BAR_GAP         = 8;

// the scientific keypad comes next to the basic one
constexpr Vector2D BASIC_SIZE      = {360, 560};
constexpr Vector2D SCIENTIFIC_SIZE = {720, 560};
constexpr Vector2D GRAPHING_SIZE   = {720, 800};

// mod's place on the scientific keypad, x takes it when graphing
constexpr size_t SWAPPED_ROW    = 4;
constexpr size_t SWAPPED_COLUMN = 3;

// it's denser where it bends on its own
constexpr size_t GRAPH_SAMPLES = 800;

// of a traced point, as long as it's still readable. With a − like the results have
static std::string coordinate(double value) {
    auto       text  = std::format("{:.6g}", value);
    const auto MINUS = text.find('-');

    if (MINUS != std::string::npos)
        text.replace(MINUS, 1, "−");

    return text;
}

// typed in as it's on the keypad
static std::optional<std::string> keypadText(const std::string& typed) {
    if (typed == "*")
        return "×";

    if (typed == "/")
        return "÷";

    if (typed == "-")
        return "−";

    return std::nullopt;
}

CCalculator::CCalculator(SP<IBackend> backend, eMode mode) : m_backend(backend), m_mode(mode) {
    m_windowSize = preferredSize();
    m_window     = CWindowBuilder::begin()->appTitle("Calculator")->appClass("hyprcalc")->preferredSize(m_windowSize)->minSize(Layout::minimumWindowSize())->commence();

    if (!m_window)
        return;

    const auto WEAK       = WP<IBackend>{backend};
    const auto BACKGROUND = CRectangleBuilder::begin()
                                ->color([WEAK] { return WEAK->getPalette()->m_colors.background; })
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                                ->commence();

    m_display          = makeUnique<CDisplay>(backend);
    m_scientificKeypad = makeUnique<CKeypad>(scientificKeys());
    m_basicKeypad      = makeUnique<CKeypad>(basicKeys());
    m_historyPanel     = makeUnique<CHistoryPanel>(backend);
    m_graph            = makeUnique<CGraph>(backend);
    m_historyPanel->setEntries(m_history.entries());

    buildTopBar();

    // the scientific keypad goes in the row or above it
    m_keypadRow = CRowLayoutBuilder::begin()->gap(Layout::GAP)->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    m_keypadRow->addChild(m_scientificKeypad->element());
    m_keypadRow->addChild(m_basicKeypad->element());

    m_keypads = CColumnLayoutBuilder::begin()->gap(Layout::GAP)->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    m_keypads->addChild(m_keypadRow);

    // what's left above goes to waste, the keys stay together with what they type into
    m_column = CColumnLayoutBuilder::begin()
                   ->gap(Layout::GAP)
                   ->justify(HT_LAYOUT_JUSTIFY_END)
                   ->align(HT_LAYOUT_ALIGN_CENTER)
                   ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_PERCENT, {0.0, 1.0}})
                   ->commence();
    m_column->addChild(m_display->element());
    m_column->addChild(m_keypads);

    // the history goes in one of these, if there's room for it
    m_panelAbove = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, 0.0}})->commence();
    m_panelAbove->setGrow(true);
    m_column->insertChild(m_panelAbove, 0);

    m_panelBeside = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_PERCENT, {0.0, 1.0}})->commence();

    const auto BODY = CRowLayoutBuilder::begin()
                          ->gap(Layout::GAP)
                          ->justify(HT_LAYOUT_JUSTIFY_CENTER)
                          ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, 0.0}})
                          ->commence();
    BODY->setGrow(true);
    BODY->addChild(m_panelBeside);
    BODY->addChild(m_column);

    m_layout = CColumnLayoutBuilder::begin()
                   ->gap(Layout::GAP)
                   ->align(HT_LAYOUT_ALIGN_CENTER)
                   ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})
                   ->commence();
    m_layout->setMargin(Layout::MARGIN);
    m_layout->addChild(m_topBar);
    m_layout->addChild(BODY);

    updateMode();
    relayout();

    m_window->setKeyFilter([this](const Input::SKeyboardKeyEvent& event) { return onKey(event); });

    m_listeners.closeRequest = m_window->m_events.closeRequest.listen([this] { m_events.closed.emit(); });
    m_listeners.resized      = m_window->m_events.resized.listen([this](const Vector2D& size) {
        m_windowSize = size;
        relayout();
    });
    m_listeners.edited       = m_display->m_events.edited.listen([this] { updatePreview(); });
    m_listeners.submitted    = m_display->m_events.submitted.listen([this] { calculate(); });
    m_listeners.history      = m_history.m_events.changed.listen([this] { m_historyPanel->setEntries(m_history.entries()); });
    m_listeners.picked       = m_historyPanel->m_events.picked.listen([this](const std::string& result) { m_display->insert(result); });
    m_listeners.cleared      = m_historyPanel->m_events.cleared.listen([this] {
        m_history.clear();
        m_display->focus();
    });
    m_listeners.viewChanged  = m_graph->m_events.viewChanged.listen([this] { replot(); });
    m_listeners.traced       = m_graph->m_events.traced.listen([this](std::optional<Vector2D> point) {
        // there's no error if there's a curve to trace
        if (!point) {
            m_display->clearResult();
            return;
        }

        m_display->showPreview(std::format("x = {}, y = {}", coordinate(point->x), coordinate(point->y)));
    });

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

void CCalculator::buildTopBar() {
    m_modes = CComboboxBuilder::begin()
                  ->items({"Basic", "Scientific", "Graphing"})
                  ->markup(false)
                  ->currentItem(m_mode)
                  ->onChanged([this](SP<CComboboxElement>, size_t mode) { setMode(sc<eMode>(mode)); })
                  ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, MODES_SIZE})
                  ->commence();

    m_angleUnits = makeUnique<CSegmented>(std::vector<std::string>{"DEG", "RAD"}, 50, ANGLE_DEGREES, [this](size_t unit) { setAngleUnit(sc<eAngleUnit>(unit)); });

    const auto HISTORY_ICON = m_backend->systemIcons()->lookupIcon("document-open-recent-symbolic");

    m_historyToggle = CButtonBuilder::begin()
                          ->label("History")
                          ->icon(HISTORY_ICON)
                          ->markup(false)
                          ->accent(m_historyShown)
                          ->fontSize(CFontSize{CFontSize::HT_FONT_H3})
                          ->onMainClick([this](SP<CButtonElement>) { toggleHistory(); })
                          ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, HISTORY_ICON->exists() ? HISTORY_ICON_SIZE : HISTORY_TOGGLE_SIZE})
                          ->commence();
    m_historyToggle->setTooltip("History");

    const auto RIGHT = CRowLayoutBuilder::begin()->gap(TOP_BAR_GAP)->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    RIGHT->addChild(m_angleUnits->element());
    RIGHT->addChild(m_historyToggle);

    // the width comes with relayout()
    m_topBar = CRowLayoutBuilder::begin()->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_AUTO, {0.0, 1.0}})->commence();
    m_topBar->addChild(m_modes);
    m_topBar->addChild(RIGHT);
}

std::vector<std::vector<SKey>> CCalculator::basicKeys() {
    return {
        {{.label = "C", .onPress = [this] { m_display->setExpression(""); }}, key("(", "("), key(")", ")"), key("÷", "÷")},
        {key("7", "7"), key("8", "8"), key("9", "9"), key("×", "×")},
        {key("4", "4"), key("5", "5"), key("6", "6"), key("−", "−")},
        {key("1", "1"), key("2", "2"), key("3", "3"), key("+", "+")},
        {key("0", "0"),
         key(".", "."),
         {.label = "⌫", .icon = m_backend->systemIcons()->lookupIcon("edit-clear-symbolic"), .onPress = [this] { m_display->eraseBackwards(); }},
         {.label = "=", .onPress = [this] { calculate(); }, .accent = true}},
    };
}

std::vector<std::vector<SKey>> CCalculator::scientificKeys() {
    return {
        {key("sin", "sin("), key("cos", "cos("), key("tan", "tan("), key("π", "π")},
        {key("sin⁻¹", "asin("), key("cos⁻¹", "acos("), key("tan⁻¹", "atan("), key("e", "e")},
        {key("ln", "ln("), key("log", "log10("), key("eˣ", "e^"), key("10ˣ", "10^")},
        {key("x²", "²"), key("xʸ", "^"), key("√", "√("), key("x⁻¹", "⁻¹")},
        {key("n!", "!"), key("|x|", "abs("), key("%", "%"), swappedKey()},
    };
}

SKey CCalculator::key(std::string&& label, std::string&& text) {
    return {.label = std::move(label), .onPress = [this, text = std::move(text)] { m_display->insert(text); }};
}

SKey CCalculator::swappedKey() {
    return m_mode == MODE_GRAPHING ? key("x", "x") : key("mod", " mod ");
}

bool CCalculator::onKey(const Input::SKeyboardKeyEvent& event) {
    if (!event.down)
        return false;

    // it's typed in wherever the focus went
    if (!m_display->focused())
        m_display->focus();

    if (event.xkbKeysym == XKB_KEY_Escape) {
        m_display->setExpression("");
        return true;
    }

    // shortcuts aren't typing
    if (event.modMask & (Input::HT_MODIFIER_CTRL | Input::HT_MODIFIER_ALT | Input::HT_MODIFIER_META))
        return false;

    if (event.utf8 == "=") {
        calculate();
        return true;
    }

    const auto TEXT = keypadText(event.utf8);
    if (!TEXT)
        return false;

    m_display->insert(*TEXT);
    return true;
}

void CCalculator::setMode(eMode mode) {
    m_mode = mode;
    updateMode();

    relayout();
    m_window->setSize(preferredSize());

    // it's back to where it starts, every time
    if (mode == MODE_GRAPHING)
        m_graph->resetView();

    // a graph or a result, for the mode
    updatePreview();

    // the mode was clicked
    m_display->focus();
}

void CCalculator::updateMode() {
    const bool SCIENTIFIC = m_mode != MODE_BASIC;

    m_scientificKeypad->element()->setVisible(SCIENTIFIC);
    m_scientificKeypad->setKey(SWAPPED_ROW, SWAPPED_COLUMN, swappedKey());
    m_angleUnits->element()->setVisible(SCIENTIFIC);
}

void CCalculator::relayout() {
    const auto LAYOUT = Layout::compute(m_windowSize, m_mode);

    m_scientificKeypad->setKeySize(LAYOUT.keySize, LAYOUT.fontScale);
    m_basicKeypad->setKeySize(LAYOUT.keySize, LAYOUT.fontScale);

    // it's either a column with the scientific keys and the row, or the row with both
    const auto SCIENTIFIC = m_scientificKeypad->element();
    m_keypads->removeChild(SCIENTIFIC);
    m_keypadRow->removeChild(SCIENTIFIC);

    if (LAYOUT.stacked)
        m_keypads->insertChild(SCIENTIFIC, 0);
    else
        m_keypadRow->insertChild(SCIENTIFIC, 0);

    m_column->rebuild()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_PERCENT, {LAYOUT.columnWidth, 1.0}})->commence();

    const bool GRAPHING = m_mode == MODE_GRAPHING;

    // it can't be shown without the room for it, and shouldn't look like it is. The graph takes its place
    const bool ROOM = LAYOUT.panel != PANEL_NONE && !GRAPHING;
    m_historyToggle->rebuild()->enabled(ROOM)->accent(ROOM && m_historyShown)->commence();

    const auto PLACE  = GRAPHING || m_historyShown ? LAYOUT.panel : PANEL_NONE;
    const auto PANEL  = GRAPHING ? m_graph->element() : m_historyPanel->element();
    const auto BESIDE = PLACE == PANEL_BESIDE;

    m_panelAbove->clearChildren();
    m_panelBeside->clearChildren();

    if (PLACE == PANEL_ABOVE)
        m_panelAbove->addChild(PANEL);
    else if (BESIDE)
        m_panelBeside->addChild(PANEL);

    m_panelAbove->setVisible(PLACE == PANEL_ABOVE);
    m_panelBeside->setVisible(BESIDE);
    m_panelBeside->rebuild()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_PERCENT, {LAYOUT.panelWidth, 1.0}})->commence();

    // over everything under it
    const auto WIDTH = LAYOUT.columnWidth + (BESIDE ? Layout::GAP + LAYOUT.panelWidth : 0.0);
    m_topBar->rebuild()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_AUTO, {WIDTH, 1.0}})->commence();
}

void CCalculator::toggleHistory() {
    m_historyShown = !m_historyShown;
    relayout();

    // it was clicked
    m_display->focus();
}

Vector2D CCalculator::preferredSize() const {
    switch (m_mode) {
        case MODE_BASIC: return BASIC_SIZE;
        case MODE_SCIENTIFIC: return SCIENTIFIC_SIZE;
        case MODE_GRAPHING: return GRAPHING_SIZE;
    }

    return BASIC_SIZE;
}

void CCalculator::setAngleUnit(eAngleUnit unit) {
    m_evaluator.setAngleUnit(unit);

    // sin(30) isn't what it was
    updatePreview();

    m_display->focus();
}

void CCalculator::updatePreview() {
    if (m_mode == MODE_GRAPHING) {
        replot();
        return;
    }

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
    // = was clicked
    m_display->focus();

    // it's drawn as it's typed, there's nothing to it
    if (m_mode == MODE_GRAPHING)
        return;

    const auto RESULT = m_evaluator.evaluate(m_display->expression());

    if (!RESULT) {
        m_display->showError(RESULT.error());
        return;
    }

    m_history.add({.expression = m_display->expression(), .result = *RESULT});
    m_evaluator.setAnswer(*RESULT);

    // to go on from
    m_display->setExpression(*RESULT);
}

void CCalculator::replot() {
    const auto EXPRESSION = m_display->expression();
    const auto RANGE      = m_graph->viewport().xRange();
    auto       samples    = m_evaluator.sample(EXPRESSION, RANGE.x, RANGE.y, GRAPH_SAMPLES);

    if (!samples) {
        m_graph->plot({});

        // nothing typed in isn't wrong
        if (EXPRESSION.empty())
            m_display->clearResult();
        else
            m_display->showError(samples.error());

        return;
    }

    m_display->clearResult();
    m_graph->plot(std::move(*samples));
}
