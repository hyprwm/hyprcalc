#include "Layout.hpp"

#include "../helpers/Memory.hpp"

#include <algorithm>
#include <cmath>

using namespace Hyprutils::Math;

// keys don't grow past this, what's left is left
constexpr double MAX_KEY_HEIGHT = 64;
constexpr double MAX_KEY_ASPECT = 1.6;

// smaller, and they're hard to hit or read
constexpr double MIN_KEY_HEIGHT = 40;
constexpr double MIN_KEY_WIDTH  = 56;

// at which the label is as big as the palette says
constexpr Vector2D FULL_FONT_KEY_SIZE = {64, 56};
constexpr float    MIN_FONT_SCALE     = 0.5F;
constexpr float    MAX_FONT_SCALE     = 1.15F;

// smaller, and it's not worth it
constexpr Vector2D MIN_HISTORY_SIZE = {220, 120};
// it's a list, any wider is a waste
constexpr double MAX_HISTORY_WIDTH = 360;

// of the room the keys get at most, the graph gets the rest
constexpr double GRAPH_KEYS_SHARE = 0.45;
// from this wide, the graph goes beside the keys rather than above them
constexpr double GRAPH_BESIDE_ASPECT = 1.25;

constexpr size_t KEYPAD_ROWS    = 5;
constexpr size_t KEYPAD_COLUMNS = 4;

// what isn't keys: the margins, the top bar and the display
static Vector2D overhead() {
    return {Layout::MARGIN * 2, (Layout::MARGIN * 2) + Layout::TOP_BAR_HEIGHT + Layout::DISPLAY_HEIGHT + (Layout::GAP * 2)};
}

// keypads are further apart than keys
static double gaps(size_t keys, size_t keypads) {
    return ((keys - 1) * Layout::KEY_GAP) + ((keypads - 1) * (Layout::GAP - Layout::KEY_GAP));
}

struct SArrangement {
    Vector2D keys;
    Vector2D gaps;
};

// keypads across and down
static SArrangement arrangement(size_t across, size_t down) {
    const auto KEYS = Vector2D{sc<double>(KEYPAD_COLUMNS * across), sc<double>(KEYPAD_ROWS * down)};
    return {.keys = KEYS, .gaps = {gaps(KEYPAD_COLUMNS * across, across), gaps(KEYPAD_ROWS * down, down)}};
}

static Vector2D keySize(const Vector2D& area, const SArrangement& arrangement) {
    // squeezed if they don't fit, it's the most there is. Whole pixels, or they could add up to just past the window
    const auto HEIGHT = std::floor(std::clamp((area.y - arrangement.gaps.y) / arrangement.keys.y, 0.0, MAX_KEY_HEIGHT));
    const auto WIDTH  = std::floor(std::clamp((area.x - arrangement.gaps.x) / arrangement.keys.x, 0.0, HEIGHT * MAX_KEY_ASPECT));

    return {WIDTH, HEIGHT};
}

// how far from too small, 1 if it isn't
static double comfort(const Vector2D& key) {
    return std::min({key.x / MIN_KEY_WIDTH, key.y / MIN_KEY_HEIGHT, 1.0});
}

struct SColumn {
    Layout::SLayout layout;
    // of the keys, without the display
    double keysHeight = 0;
};

// the keys, in the area for them
static SColumn column(const Vector2D& area, eMode mode) {
    const bool TWO_KEYPADS = mode != MODE_BASIC;

    // the scientific keys go on top of the basic ones if they'd be less cramped there
    const auto SIDE    = arrangement(TWO_KEYPADS ? 2 : 1, 1);
    const auto STACKED = arrangement(1, 2);
    const bool STACK   = TWO_KEYPADS && comfort(keySize(area, STACKED)) > comfort(keySize(area, SIDE));

    const auto CHOSEN = STACK ? STACKED : SIDE;
    const auto KEY    = keySize(area, CHOSEN);

    // narrow keys have long labels, sin⁻¹ and the like
    const auto FONT_SCALE = std::min(KEY.y / FULL_FONT_KEY_SIZE.y, KEY.x / FULL_FONT_KEY_SIZE.x);

    // flat keys are narrow too, the top bar and the display still need the room
    const auto BASIC        = arrangement(1, 1);
    const auto MIN_WIDTH    = std::min(area.x, (MIN_KEY_WIDTH * BASIC.keys.x) + BASIC.gaps.x);
    const auto COLUMN_WIDTH = std::max((KEY.x * CHOSEN.keys.x) + CHOSEN.gaps.x, MIN_WIDTH);

    return {
        .layout =
            {
                .keySize     = KEY,
                .fontScale   = std::clamp(sc<float>(FONT_SCALE), MIN_FONT_SCALE, MAX_FONT_SCALE),
                .columnWidth = COLUMN_WIDTH,
                .stacked     = STACK,
            },
        .keysHeight = (KEY.y * CHOSEN.keys.y) + CHOSEN.gaps.y,
    };
}

static Layout::SLayout withHistory(const Vector2D& area, eMode mode) {
    auto [layout, keysHeight] = column(area, mode);

    // beside it, it's as tall as the window. Otherwise above the display, in what the keys leave
    const auto SPARE_WIDTH  = area.x - layout.columnWidth - Layout::GAP;
    const auto SPARE_HEIGHT = area.y - keysHeight;

    if (SPARE_WIDTH >= MIN_HISTORY_SIZE.x) {
        layout.panel      = PANEL_BESIDE;
        layout.panelWidth = std::floor(std::min(SPARE_WIDTH, MAX_HISTORY_WIDTH));
    } else if (SPARE_HEIGHT >= MIN_HISTORY_SIZE.y)
        layout.panel = PANEL_ABOVE;

    return layout;
}

// it's what the mode is for, so it's always there and the keys make room for it
static Layout::SLayout withGraph(const Vector2D& area, bool wide) {
    if (!wide) {
        auto layout  = column({area.x, area.y * GRAPH_KEYS_SHARE}, MODE_GRAPHING).layout;
        layout.panel = PANEL_ABOVE;
        return layout;
    }

    auto layout       = column({area.x * GRAPH_KEYS_SHARE, area.y}, MODE_GRAPHING).layout;
    layout.panel      = PANEL_BESIDE;
    layout.panelWidth = std::floor(area.x - layout.columnWidth - Layout::GAP);
    return layout;
}

Layout::SLayout Layout::compute(const Vector2D& windowSize, eMode mode) {
    const auto AREA = windowSize - overhead();

    if (mode == MODE_GRAPHING)
        return withGraph(AREA, windowSize.x >= windowSize.y * GRAPH_BESIDE_ASPECT);

    return withHistory(AREA, mode);
}

Vector2D Layout::minimumWindowSize() {
    const auto BASIC = arrangement(1, 1);
    return Vector2D{MIN_KEY_WIDTH, MIN_KEY_HEIGHT} * BASIC.keys + BASIC.gaps + overhead();
}
