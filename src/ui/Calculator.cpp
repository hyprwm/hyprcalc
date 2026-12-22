#include "Calculator.hpp"
#include "Display.hpp"
#include "Keypad.hpp"
#include "Segmented.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Combobox.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/window/Window.hpp>

#include <optional>

#include <xkbcommon/xkbcommon-keysyms.h>

using namespace Hyprtoolkit;

constexpr double                    MARGIN = 16;
constexpr size_t                    GAP    = 12;

constexpr Hyprutils::Math::Vector2D MODES_SIZE = {120, 30};

// the scientific keypad comes next to the basic one
constexpr Hyprutils::Math::Vector2D BASIC_SIZE      = {360, 560};
constexpr Hyprutils::Math::Vector2D SCIENTIFIC_SIZE = {720, 560};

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
    m_window = CWindowBuilder::begin()->appTitle("Calculator")->appClass("hyprcalc")->preferredSize(windowSize())->commence();

    if (!m_window)
        return;

    const auto WEAK       = WP<IBackend>{backend};
    const auto BACKGROUND = CRectangleBuilder::begin()
                                ->color([WEAK] { return WEAK->getPalette()->m_colors.background; })
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                                ->commence();

    m_modes            = CComboboxBuilder::begin()
                             ->items({"Basic", "Scientific"})
                             ->markup(false)
                             ->currentItem(m_mode)
                             ->onChanged([this](SP<CComboboxElement>, size_t mode) { setMode(sc<eMode>(mode)); })
                             ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, MODES_SIZE})
                             ->commence();
    m_angleUnits       = makeUnique<CSegmented>(std::vector<std::string>{"DEG", "RAD"}, 50, ANGLE_DEGREES, [this](size_t unit) { setAngleUnit(sc<eAngleUnit>(unit)); });
    m_display          = makeUnique<CDisplay>(backend);
    m_scientificKeypad = makeUnique<CKeypad>(scientificKeys());
    m_basicKeypad      = makeUnique<CKeypad>(basicKeys());

    const auto TOP_BAR =
        CRowLayoutBuilder::begin()->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    TOP_BAR->addChild(m_modes);
    TOP_BAR->addChild(m_angleUnits->element());

    // whatever the display leaves
    const auto KEYPADS = CRowLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, 0.0}})->commence();
    KEYPADS->setGrow(true);
    KEYPADS->addChild(m_scientificKeypad->element());
    KEYPADS->addChild(m_basicKeypad->element());

    m_layout = CColumnLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})->commence();
    m_layout->setMargin(MARGIN);
    m_layout->addChild(TOP_BAR);
    m_layout->addChild(m_display->element());
    m_layout->addChild(KEYPADS);

    updateMode();

    m_window->setKeyFilter([this](const Input::SKeyboardKeyEvent& event) { return onKey(event); });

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

std::vector<std::vector<SKey>> CCalculator::basicKeys() {
    return {
        {{.label = "C", .onPress = [this] { m_display->setExpression(""); }}, key("(", "("), key(")", ")"), key("÷", "÷")},
        {key("7", "7"), key("8", "8"), key("9", "9"), key("×", "×")},
        {key("4", "4"), key("5", "5"), key("6", "6"), key("−", "−")},
        {key("1", "1"), key("2", "2"), key("3", "3"), key("+", "+")},
        {key("0", "0"), key(".", "."), {.label = "⌫", .onPress = [this] { m_display->eraseBackwards(); }}, {.label = "=", .onPress = [this] { calculate(); }, .accent = true}},
    };
}

std::vector<std::vector<SKey>> CCalculator::scientificKeys() {
    return {
        {key("sin", "sin("), key("cos", "cos("), key("tan", "tan("), key("π", "π")},  {key("sin⁻¹", "asin("), key("cos⁻¹", "acos("), key("tan⁻¹", "atan("), key("e", "e")},
        {key("ln", "ln("), key("log", "log10("), key("eˣ", "e^"), key("10ˣ", "10^")}, {key("x²", "²"), key("xʸ", "^"), key("√", "√("), key("x⁻¹", "⁻¹")},
        {key("n!", "!"), key("|x|", "abs("), key("%", "%"), key("mod", " mod ")},
    };
}

SKey CCalculator::key(std::string&& label, std::string&& text) {
    return {.label = std::move(label), .onPress = [this, text = std::move(text)] { m_display->insert(text); }};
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

    m_window->setSize(windowSize());

    // the mode was clicked
    m_display->focus();
}

void CCalculator::updateMode() {
    const bool SCIENTIFIC = m_mode == MODE_SCIENTIFIC;

    m_scientificKeypad->element()->setVisible(SCIENTIFIC);
    m_angleUnits->element()->setVisible(SCIENTIFIC);

    // side by side, as big as each other
    m_scientificKeypad->setWidth(0.5F);
    m_basicKeypad->setWidth(SCIENTIFIC ? 0.5F : 1.F);
}

Hyprutils::Math::Vector2D CCalculator::windowSize() const {
    return m_mode == MODE_SCIENTIFIC ? SCIENTIFIC_SIZE : BASIC_SIZE;
}

void CCalculator::setAngleUnit(eAngleUnit unit) {
    m_evaluator.setAngleUnit(unit);

    // sin(30) isn't what it was
    updatePreview();

    m_display->focus();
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
    // = was clicked
    m_display->focus();

    const auto RESULT = m_evaluator.evaluate(m_display->expression());

    if (!RESULT) {
        m_display->showError(RESULT.error());
        return;
    }

    // to go on from
    m_display->setExpression(*RESULT);
}
