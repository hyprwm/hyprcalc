#include "History.hpp"

void CHistory::add(SCalculation&& calculation) {
    if (calculation.expression == calculation.result)
        return;

    if (!m_entries.empty() && m_entries.back() == calculation)
        return;

    m_entries.emplace_back(std::move(calculation));

    if (m_entries.size() > MAX_ENTRIES)
        m_entries.pop_front();

    m_events.changed.emit();
}

void CHistory::clear() {
    if (m_entries.empty())
        return;

    m_entries.clear();
    m_events.changed.emit();
}

const std::deque<SCalculation>& CHistory::entries() const {
    return m_entries;
}
