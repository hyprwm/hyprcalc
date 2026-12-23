#pragma once

#include "../helpers/Memory.hpp"

#include <functional>
#include <string>
#include <vector>

#include <hyprutils/math/Vector2D.hpp>

namespace Hyprtoolkit {
    class CButtonElement;
    class CColumnLayoutElement;
    class IElement;
    class ISystemIconDescription;
}

struct SKey {
    std::string label;
    // instead of the label, if the theme has it
    SP<Hyprtoolkit::ISystemIconDescription> icon;
    std::function<void()>                   onPress;

    // stands out, like =
    bool accent = false;
};

// rows of equally sized keys
class CKeypad {
  public:
    CKeypad(std::vector<std::vector<SKey>>&& rows);
    ~CKeypad() = default;

    CKeypad(const CKeypad&) = delete;
    CKeypad(CKeypad&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    // of every key, and of the labels on them of the palette's
    void setKeySize(const Hyprutils::Math::Vector2D& size, float fontScale);
    // what's on it and what it does
    void setKey(size_t row, size_t column, SKey&& key);

  private:
    SP<Hyprtoolkit::CColumnLayoutElement>                     m_grid;
    std::vector<std::vector<SP<Hyprtoolkit::CButtonElement>>> m_rows;
};
