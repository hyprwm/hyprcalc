#include <ui/Layout.hpp>

#include <gtest/gtest.h>

#include <cmath>

using namespace Hyprutils::Math;

TEST(Layout, keysDontStretchInTallWindows) {
    const auto LAYOUT = Layout::compute({360, 1400}, MODE_BASIC);

    EXPECT_EQ(LAYOUT.keySize.y, 64);
    EXPECT_LT(LAYOUT.keySize.x, LAYOUT.keySize.y * 1.6 + 0.001);
}

TEST(Layout, keysDontStretchInWideWindows) {
    const auto LAYOUT = Layout::compute({1600, 560}, MODE_BASIC);

    EXPECT_EQ(LAYOUT.keySize.x, std::floor(LAYOUT.keySize.y * 1.6));
    EXPECT_LT(LAYOUT.columnWidth, 1600 / 2);
}

TEST(Layout, everythingFitsInTheSmallestWindow) {
    const auto SIZE   = Layout::minimumWindowSize();
    const auto LAYOUT = Layout::compute(SIZE, MODE_BASIC);

    EXPECT_GE(LAYOUT.keySize.x, 56);
    EXPECT_GE(LAYOUT.keySize.y, 40);
    EXPECT_LE(LAYOUT.columnWidth, SIZE.x - (Layout::MARGIN * 2));
}

TEST(Layout, keysShrinkInShortWindows) {
    const auto SHORT = Layout::compute({360, 460}, MODE_BASIC);
    const auto TALL  = Layout::compute({360, 700}, MODE_BASIC);

    EXPECT_LT(SHORT.keySize.y, TALL.keySize.y);
    EXPECT_LT(SHORT.fontScale, TALL.fontScale);
}

TEST(Layout, historyGoesWhereTheresRoom) {
    EXPECT_EQ(Layout::compute({360, 1000}, MODE_BASIC).panel, PANEL_ABOVE);
    EXPECT_EQ(Layout::compute({360, 560}, MODE_BASIC).panel, PANEL_NONE);

    const auto WIDE = Layout::compute({1100, 560}, MODE_BASIC);
    EXPECT_EQ(WIDE.panel, PANEL_BESIDE);
    EXPECT_LE(WIDE.columnWidth + Layout::GAP + WIDE.panelWidth, 1100 - (Layout::MARGIN * 2));

    // the scientific keys take the room
    EXPECT_EQ(Layout::compute({760, 600}, MODE_SCIENTIFIC).panel, PANEL_NONE);
}

TEST(Layout, graphGoesAboveOrBesideTheKeys) {
    const auto TALL = Layout::compute({720, 800}, MODE_GRAPHING);
    EXPECT_EQ(TALL.panel, PANEL_ABOVE);

    // the graph above the display gets more than the keys under it
    const auto AREA = Vector2D{720, 800} - Vector2D{Layout::MARGIN * 2, (Layout::MARGIN * 2) + Layout::TOP_BAR_HEIGHT + Layout::DISPLAY_HEIGHT + (Layout::GAP * 2)};
    const auto KEYS = (TALL.keySize.y * 5) + (Layout::KEY_GAP * 4);
    EXPECT_GT(AREA.y - KEYS - Layout::GAP, KEYS);

    const auto WIDE = Layout::compute({1100, 600}, MODE_GRAPHING);
    EXPECT_EQ(WIDE.panel, PANEL_BESIDE);
    EXPECT_GT(WIDE.panelWidth, WIDE.columnWidth);
    EXPECT_LE(WIDE.columnWidth + Layout::GAP + WIDE.panelWidth, 1100 - (Layout::MARGIN * 2));
}

TEST(Layout, graphIsThereInTheSmallestWindow) {
    EXPECT_NE(Layout::compute(Layout::minimumWindowSize(), MODE_GRAPHING).panel, PANEL_NONE);
}

TEST(Layout, scientificKeysStackWhereTheyreLessCramped) {
    EXPECT_TRUE(Layout::compute({360, 1000}, MODE_SCIENTIFIC).stacked);
    EXPECT_FALSE(Layout::compute({720, 560}, MODE_SCIENTIFIC).stacked);
    EXPECT_FALSE(Layout::compute({900, 480}, MODE_SCIENTIFIC).stacked);

    // flat keys are better than ones too narrow for their labels, and don't make everything narrow
    const auto FLAT = Layout::compute({360, 560}, MODE_SCIENTIFIC);
    EXPECT_TRUE(FLAT.stacked);
    EXPECT_GE(FLAT.columnWidth, Layout::minimumWindowSize().x - (Layout::MARGIN * 2));

    EXPECT_FALSE(Layout::compute({360, 1000}, MODE_BASIC).stacked);
}
