#include "ui/LocalTime.h"
#include "domain/Timestamp.h"
#include <gtest/gtest.h>

#include <cstdint>
#include <string>

// 結果は PC のタイムゾーンによって変わるので、決まった文字列とは比べられない。
// UTC との差が、実在するタイムゾーンの範囲（-12〜+14 時間、15 分単位）に収まることを確かめる。
TEST(LocalTimeTest, DiffersFromUtcByValidOffset) {
    constexpr std::int64_t kTime = 1793716500; // 2026-11-03T14:35:00Z
    constexpr std::int64_t kHour = 3600;

    std::string text = formatLocalTime(kTime);

    ASSERT_EQ(text.size(), 16u) << text; // YYYY-MM-DD HH:MM
    text[10] = 'T';
    const auto local = timestamp::parse(text + ":00Z");
    ASSERT_TRUE(local.has_value()) << text;
    const std::int64_t offset = *local - kTime;
    EXPECT_GE(offset, -12 * kHour);
    EXPECT_LE(offset, 14 * kHour);
    EXPECT_EQ(offset % (kHour / 4), 0);
}
