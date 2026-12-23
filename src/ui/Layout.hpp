#pragma once

#include <cstdint>

#include <hyprutils/math/Vector2D.hpp>

// in the order of the switch
enum eMode : uint8_t {
    MODE_BASIC = 0,
    MODE_SCIENTIFIC,
    MODE_GRAPHING,
};

// of what goes with the display and the keys
enum ePanelPlace : uint8_t {
    // there's no room for it
    PANEL_NONE = 0,
    // what the keys leave above the display
    PANEL_ABOVE,
    // next to the display and the keys
    PANEL_BESIDE,
};

namespace Layout {
    // around everything
    constexpr double MARGIN = 16;
    // between the top bar, the display and the keypads
    constexpr double GAP            = 12;
    constexpr double KEY_GAP        = 6;
    constexpr double TOP_BAR_HEIGHT = 30;
    constexpr double DISPLAY_HEIGHT = 112;

    // where everything goes, for a window size
    struct SLayout {
        Hyprutils::Math::Vector2D keySize;
        // of the key labels, of the palette's
        float fontScale = 1.F;
        // of the display and the keys, which can be narrower
        double columnWidth = 0;
        // the scientific keys go above the basic ones, not next to them
        bool stacked = false;

        // where the history goes if there's room for it, or the graph
        ePanelPlace panel = PANEL_NONE;
        // beside the column
        double panelWidth = 0;
    };

    SLayout compute(const Hyprutils::Math::Vector2D& windowSize, eMode mode);

    // the basic mode fits in it
    Hyprutils::Math::Vector2D minimumWindowSize();
}
