#include "domain/Ranking.h"
#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace {

// 「順位:名前」を並べた文字列にして、比べやすくする
std::string summarize(const std::vector<RankingEntry>& entries) {
    std::string out;
    for (const auto& e : entries) {
        out += std::to_string(e.rank) + ":" + e.record.player + " ";
    }
    return out;
}

} // namespace

TEST(RankingTest, NoRecordsMeansEmptyRanking) {
    EXPECT_TRUE(rankScores({}, "Easy").empty());
}

TEST(RankingTest, SortsByAttemptsWithinDifficulty) {
    const std::vector<ScoreRecord> records{
        {"A", "Easy", 5},
        {"B", "Easy", 2},
        {"C", "Hard", 1}, // 別の難易度は対象外
        {"D", "Easy", 4},
    };

    EXPECT_EQ(summarize(rankScores(records, "Easy")), "1:B 2:D 3:A ");
}

TEST(RankingTest, TiesShareRankAndKeepRecordedOrder) {
    const std::vector<ScoreRecord> records{
        {"A", "Easy", 3},
        {"B", "Easy", 2},
        {"C", "Easy", 3},
        {"D", "Easy", 4},
    };

    EXPECT_EQ(summarize(rankScores(records, "Easy")), "1:B 2:A 2:C 4:D ");
}

TEST(RankingTest, KeepsOnlyTopEntries) {
    std::vector<ScoreRecord> records;
    for (int attempts = 20; attempts >= 1; --attempts) {
        records.push_back({"P", "Hard", attempts});
    }

    const auto entries = rankScores(records, "Hard");

    ASSERT_EQ(entries.size(), kRankingSize);
    EXPECT_EQ(entries.front().record.attempts, 1);
    EXPECT_EQ(entries.back().record.attempts, 10);
    EXPECT_EQ(rankScores(records, "Hard", 3).size(), 3u);
}
