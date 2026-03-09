#include <gtest/gtest.h>
#include "core/bar.hpp"
#include "data/csv_loader.hpp"

TEST(BarTest, TimeframeToSeconds) {
    EXPECT_EQ(timeframe_to_seconds("M1"),  60);
    EXPECT_EQ(timeframe_to_seconds("M5"),  300);
    EXPECT_EQ(timeframe_to_seconds("M15"), 900);
    EXPECT_EQ(timeframe_to_seconds("M30"), 1800);
    EXPECT_EQ(timeframe_to_seconds("H1"),  3600);
    EXPECT_EQ(timeframe_to_seconds("H4"),  14400);
    EXPECT_EQ(timeframe_to_seconds("D1"),  86400);
    EXPECT_EQ(timeframe_to_seconds("W1"),  604800);
}

TEST(BarTest, DefaultTimeframe) {
    EXPECT_EQ(timeframe_to_seconds("UNKNOWN"), 3600);
}

TEST(BarTest, BarFieldsInitialization) {
    Bar bar{};
    bar.timestamp = 1704067200000LL;
    bar.open      = 1.1000;
    bar.high      = 1.1050;
    bar.low       = 1.0980;
    bar.close     = 1.1030;
    bar.volume    = 1000.0;
    bar.symbol    = "EURUSD";
    bar.timeframe = "H1";

    EXPECT_EQ(bar.timestamp, 1704067200000LL);
    EXPECT_DOUBLE_EQ(bar.open,  1.1000);
    EXPECT_DOUBLE_EQ(bar.high,  1.1050);
    EXPECT_DOUBLE_EQ(bar.low,   1.0980);
    EXPECT_DOUBLE_EQ(bar.close, 1.1030);
    EXPECT_EQ(bar.symbol,    "EURUSD");
    EXPECT_EQ(bar.timeframe, "H1");
}

TEST(TickTest, FieldsInitialization) {
    Tick tick{};
    tick.timestamp = 1704067200000LL;
    tick.bid       = 1.1000;
    tick.ask       = 1.1002;
    tick.volume    = 10.0;
    tick.symbol    = "EURUSD";

    EXPECT_EQ(tick.timestamp, 1704067200000LL);
    EXPECT_DOUBLE_EQ(tick.bid, 1.1000);
    EXPECT_DOUBLE_EQ(tick.ask, 1.1002);
    EXPECT_EQ(tick.symbol, "EURUSD");
}

TEST(ResampleTest, H1toH4) {
    std::vector<Bar> bars;
    for (int i = 0; i < 8; ++i) {
        Bar b{};
        b.timestamp = 1704067200000LL + static_cast<int64_t>(i) * 3600000LL;
        b.open      = 1.1000 + i * 0.001;
        b.high      = 1.1050 + i * 0.001;
        b.low       = 1.0980 + i * 0.001;
        b.close     = 1.1030 + i * 0.001;
        b.volume    = 100.0;
        b.symbol    = "EURUSD";
        b.timeframe = "H1";
        bars.push_back(b);
    }

    auto resampled = resample_bars(bars, "H4");
    EXPECT_EQ(resampled.size(), 2u);
    EXPECT_EQ(resampled[0].timeframe, "H4");
}
