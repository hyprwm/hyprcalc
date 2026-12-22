#pragma once

#include <deque>
#include <string>

#include <hyprutils/signal/Signal.hpp>

struct SCalculation {
    std::string expression;
    std::string result;

    bool        operator==(const SCalculation&) const = default;
};

// what's been calculated, only for as long as it's open
class CHistory {
  public:
    // the oldest are forgotten past it
    static constexpr size_t MAX_ENTRIES = 100;

    // not if it's nothing new: the last one again, or 5 = 5
    void                            add(SCalculation&& calculation);
    void                            clear();

    const std::deque<SCalculation>& entries() const;

    struct {
        Hyprutils::Signal::CSignalT<> changed;
    } m_events;

  private:
    // oldest first
    std::deque<SCalculation> m_entries;
};
