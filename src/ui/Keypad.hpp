#pragma once

#include "../helpers/Memory.hpp"

#include <functional>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    class CColumnLayoutElement;
    class IElement;
}

struct SKey {
    std::string           label;
    std::function<void()> onPress;

    // stands out, like =
    bool accent = false;
};

// rows of equally sized keys, filling whatever space it gets
class CKeypad {
  public:
    // every row should be as long
    CKeypad(std::vector<std::vector<SKey>>&& rows);
    ~CKeypad() = default;

    CKeypad(const CKeypad&) = delete;
    CKeypad(CKeypad&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    // of the row it's in, all of it by default
    void setWidth(float width);

  private:
    SP<Hyprtoolkit::CColumnLayoutElement> m_grid;
};
