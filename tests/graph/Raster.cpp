#include <graph/Raster.hpp>
#include <helpers/Memory.hpp>

#include <hyprgraphics/image/PixelBuffer.hpp>
#include <hyprtoolkit/palette/Color.hpp>

#include <gtest/gtest.h>

#include <array>

using namespace Hyprutils::Math;
using Hyprtoolkit::CHyprColor;

using Pixel = std::array<uint8_t, 4>;

static const CHyprColor               RED         = {1.F, 0.F, 0.F, 1.F};
static const CHyprColor               HALF_WHITE  = {1.F, 1.F, 1.F, 0.5F};
static const Pixel                    TRANSPARENT = {0, 0, 0, 0};
static const Pixel                    OPAQUE_RED  = {0, 0, 255, 255};
static const Pixel                    HALF_OPAQUE = {128, 128, 128, 128};

static SP<Hyprgraphics::CPixelBuffer> buffer(const Vector2D& size) {
    return Hyprgraphics::CPixelBuffer::create(size).value();
}

// B G R A
static Pixel pixel(Hyprgraphics::CPixelBuffer& buffer, size_t x, size_t y) {
    const auto DATA = buffer.data().subspan((y * buffer.stride()) + (x * 4), 4);
    return {DATA[0], DATA[1], DATA[2], DATA[3]};
}

TEST(Raster, staysInTheClip) {
    const auto BUFFER = buffer({10, 10});

    CRaster{*BUFFER, {2, 2, 4, 4}}.rect({0, 0, 10, 10}, RED);

    for (size_t y = 0; y < 10; ++y) {
        for (size_t x = 0; x < 10; ++x) {
            const bool INSIDE = x >= 2 && x < 6 && y >= 2 && y < 6;
            EXPECT_EQ(pixel(*BUFFER, x, y), INSIDE ? OPAQUE_RED : TRANSPARENT) << x << ", " << y;
        }
    }
}

TEST(Raster, blendsPremultiplied) {
    const auto BUFFER = buffer({2, 1});
    CRaster    raster{*BUFFER, {0, 0, 2, 1}};

    raster.rect({0, 0, 1, 1}, HALF_WHITE);
    EXPECT_EQ(pixel(*BUFFER, 0, 0), HALF_OPAQUE);

    raster.rect({1, 0, 1, 1}, {0.F, 0.F, 0.F, 1.F});
    raster.rect({1, 0, 1, 1}, HALF_WHITE);
    EXPECT_EQ(pixel(*BUFFER, 1, 0), (Pixel{128, 128, 128, 255}));
}

TEST(Raster, linesAreAsWideAsAsked) {
    const auto                  BUFFER = buffer({20, 20});
    const std::vector<Vector2D> POINTS = {{2, 10}, {18, 10}};

    CRaster{*BUFFER, {0, 0, 20, 20}}.polyline(POINTS, 4, RED);

    // 8 to 12 is covered fully, nothing is past it
    for (size_t y = 0; y < 20; ++y) {
        EXPECT_EQ(pixel(*BUFFER, 10, y), y >= 8 && y < 12 ? OPAQUE_RED : TRANSPARENT) << y;
    }
}

TEST(Raster, joinsArentBlendedTwice) {
    const auto                  BUFFER = buffer({20, 20});
    const std::vector<Vector2D> POINTS = {{2, 10}, {10, 10}, {18, 10}};

    CRaster{*BUFFER, {0, 0, 20, 20}}.polyline(POINTS, 2, HALF_WHITE);

    EXPECT_EQ(pixel(*BUFFER, 10, 10), HALF_OPAQUE);
    EXPECT_EQ(pixel(*BUFFER, 6, 10), HALF_OPAQUE);
}

TEST(Raster, linesFromFarOffAreStillThere) {
    const auto                  BUFFER = buffer({20, 20});
    const std::vector<Vector2D> POINTS = {{-1e30, 10.0}, {1e30, 10.0}};

    CRaster{*BUFFER, {0, 0, 20, 20}}.polyline(POINTS, 2, RED);

    EXPECT_EQ(pixel(*BUFFER, 5, 10), OPAQUE_RED);
    EXPECT_EQ(pixel(*BUFFER, 5, 5), TRANSPARENT);
}
