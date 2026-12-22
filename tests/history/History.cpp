#include <history/History.hpp>

#include <gtest/gtest.h>

#include <format>

TEST(History, forgetsTheOldest) {
    CHistory history;

    for (size_t i = 0; i <= CHistory::MAX_ENTRIES; ++i) {
        history.add({.expression = std::format("{}+1", i), .result = std::format("{}", i + 1)});
    }

    EXPECT_EQ(history.entries().size(), CHistory::MAX_ENTRIES);
    EXPECT_EQ(history.entries().front().expression, "1+1");
    EXPECT_EQ(history.entries().back().expression, std::format("{}+1", CHistory::MAX_ENTRIES));
}

TEST(History, skipsWhatsNothingNew) {
    CHistory history;
    size_t   changes  = 0;
    auto     listener = history.m_events.changed.listen([&changes] { ++changes; });

    history.add({.expression = "2+2", .result = "4"});
    history.add({.expression = "2+2", .result = "4"});
    history.add({.expression = "5", .result = "5"});
    EXPECT_EQ(history.entries().size(), 1);

    // the angle unit changed in between
    history.add({.expression = "sin(1)", .result = "0.017452406437"});
    history.add({.expression = "sin(1)", .result = "0.841470984808"});
    EXPECT_EQ(history.entries().size(), 3);

    history.clear();
    history.clear();
    EXPECT_TRUE(history.entries().empty());

    EXPECT_EQ(changes, 4);
}
