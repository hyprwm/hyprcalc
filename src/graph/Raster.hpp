#pragma once

#include <span>

#include <hyprutils/math/Box.hpp>
#include <hyprutils/math/Vector2D.hpp>

namespace Hyprgraphics {
    class CPixelBuffer;
}

namespace Hyprtoolkit {
    class CHyprColor;
}

// draws into premultiplied ARGB8888 pixels, over what's there. Everything is in pixels
class CRaster {
  public:
    // nothing outside of the clip is touched
    CRaster(Hyprgraphics::CPixelBuffer& buffer, const Hyprutils::Math::CBox& clip);

    // in whole pixels, so that it's crisp
    void rect(const Hyprutils::Math::CBox& box, const Hyprtoolkit::CHyprColor& color);
    // smooth, with round ends and joins
    void polyline(std::span<const Hyprutils::Math::Vector2D> points, double width, const Hyprtoolkit::CHyprColor& color);
    void disc(const Hyprutils::Math::Vector2D& center, double radius, const Hyprtoolkit::CHyprColor& color);

  private:
    struct SPixels {
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    };

    // of the box that are in the clip
    SPixels                     pixels(const Hyprutils::Math::CBox& box) const;
    void                        blend(int x, int y, const Hyprtoolkit::CHyprColor& color, double coverage);

    Hyprgraphics::CPixelBuffer& m_buffer;
    SPixels                     m_clip;
};
