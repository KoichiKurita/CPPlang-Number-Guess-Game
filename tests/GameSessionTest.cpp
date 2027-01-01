#include "app/GameSession.h"
#include "FakeScoreRepository.h"
#include "FixedClock.h"
#include "MockRandom.h"
#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <variant>

TEST(GameSessionTest, NotPlayingBeforeStart) {
    MockRandom random(5);
    FakeScoreRepository repo;
    FixedClock clock;
    GameSession session(random, repo, clock);

    EXPECT_FALSE(session.isPlaying());
    EXPECT_EQ(session.attempts(), 0);
    EXPECT_THROW(session.submitGuess(5), std::logic_error);
    EXPECT_THROW(static_cast<void>(session.difficulty()), std::logic_error);
}

TEST(GameSessionTest, StartGeneratesAnswerInDifficultyRange) {
    MockRandom random(30);
    FakeScoreRepository repo;
    FixedClock clock;
    GameSession session(random, repo, clock);

    session.start("Ko1", Difficulty::Normal());

    EXPECT_TRUE(session.isPlaying());
    EXPECT_EQ(session.difficulty().name, "Normal");
    EXPECT_EQ(random.lastMin(), 1);
    EXPECT_EQ(random.lastMax(), 50);
}

TEST(GameSessionTest, WrongGuessReturnsHintWithoutReport) {
    MockRandom random(5);
    FakeScoreRepository repo;
    FixedClock clock;
    GameSession session(random, repo, clock);
    session.start("Ko1", Difficulty::Easy());

    const GuessOutcome outcome = session.submitGuess(3);

    EXPECT_TRUE(std::holds_alternative<TooSmall>(outcome.event));
    EXPECT_FALSE(outcome.report.has_value());
    EXPECT_TRUE(session.isPlaying());
    EXPECT_EQ(session.attempts(), 1);
    EXPECT_TRUE(repo.records().empty()); // まだ保存しない
}

TEST(GameSessionTest, CorrectGuessFinishesAndSavesScore) {
    MockRandom random(5);
    FakeScoreRepository repo;
    FixedClock clock;
    GameSession session(random, repo, clock);
    session.start("Ko1", Difficulty::Easy());
    session.submitGuess(8);

    const GuessOutcome outcome = session.submitGuess(5);

    ASSERT_TRUE(std::holds_alternative<Correct>(outcome.event));
    EXPECT_EQ(std::get<Correct>(outcome.event).attempts, 2);
    EXPECT_FALSE(session.isPlaying());

    ASSERT_TRUE(outcome.report.has_value());
    EXPECT_TRUE(outcome.report->isNewRecord);
    ASSERT_TRUE(outcome.report->best.has_value());
    EXPECT_EQ(outcome.report->best->player, "Ko1");
    EXPECT_TRUE(outcome.report->warnings.empty());

    ASSERT_EQ(repo.records().size(), 1u);
    EXPECT_EQ(repo.records()[0].attempts, 2);
}

TEST(GameSessionTest, GuessAfterFinishThrows) {
    MockRandom random(5);
    FakeScoreRepository repo;
    FixedClock clock;
    GameSession session(random, repo, clock);
    session.start("Ko1", Difficulty::Easy());
    session.submitGuess(5);

    EXPECT_THROW(session.submitGuess(5), std::logic_error);
    EXPECT_EQ(repo.records().size(), 1u); // 二重に保存されない
}

TEST(GameSessionTest, RestartResetsAttempts) {
    MockRandom random(5);
    FakeScoreRepository repo;
    FixedClock clock;
    GameSession session(random, repo, clock);
    session.start("Ko1", Difficulty::Easy());
    session.submitGuess(1);
    session.submitGuess(2);

    session.start("Bob", Difficulty::Hard()); // 途中で新しいゲームを始める

    EXPECT_TRUE(session.isPlaying());
    EXPECT_EQ(session.attempts(), 0);
    EXPECT_EQ(session.difficulty().name, "Hard");
}

TEST(GameSessionTest, ReportContainsWarningsWhenSaveFails) {
    MockRandom random(5);
    FakeScoreRepository repo;
    repo.failOnSave = true;
    FixedClock clock;
    GameSession session(random, repo, clock);
    session.start("Ko1", Difficulty::Easy());

    const GuessOutcome outcome = session.submitGuess(5);

    ASSERT_TRUE(outcome.report.has_value());
    ASSERT_EQ(outcome.report->warnings.size(), 1u);
    EXPECT_FALSE(outcome.report->best.has_value());
}

// 正解したときの日時（時計から取得）をスコアに記録する
TEST(GameSessionTest, RecordsPlayedAtFromClock) {
    MockRandom random(5);
    FakeScoreRepository repo;
    FixedClock clock(1793716507);
    GameSession session(random, repo, clock);
    session.start("Ko1", Difficulty::Easy());

    session.submitGuess(5);

    ASSERT_EQ(repo.records().size(), 1u);
    EXPECT_EQ(repo.records()[0].playedAt, std::optional<std::int64_t>(1793716507));
}

namespace {

// Easy の上限の回数まで、外れの予想（1）を続ける。最後の結果を返す
GuessOutcome missUntilLimit(GameSession& session) {
    GuessOutcome outcome{TooSmall{0}, std::nullopt};
    for (int i = 0; i < Difficulty::Easy().maxAttempts; ++i) {
        outcome = session.submitGuess(1);
    }
    return outcome;
}

} // namespace

// 上限の回数まで外したらゲームオーバーで終了し、スコアは保存しない
TEST(GameSessionTest, GameOverEndsGameWithoutSavingScore) {
    MockRandom random(5);
    FakeScoreRepository repo;
    FixedClock clock;
    GameSession session(random, repo, clock);
    session.start("Ko1", Difficulty::Easy());

    const GuessOutcome outcome = missUntilLimit(session);

    ASSERT_TRUE(std::holds_alternative<GameOver>(outcome.event));
    EXPECT_EQ(std::get<GameOver>(outcome.event).answer, 5);
    EXPECT_FALSE(outcome.report.has_value());
    EXPECT_TRUE(repo.records().empty());
}

TEST(GameSessionTest, GuessAfterGameOverThrows) {
    MockRandom random(5);
    FakeScoreRepository repo;
    FixedClock clock;
    GameSession session(random, repo, clock);
    session.start("Ko1", Difficulty::Easy());
    missUntilLimit(session);

    EXPECT_FALSE(session.isPlaying());
    EXPECT_THROW(session.submitGuess(5), std::logic_error);
}

// ---- ランキング ----
TEST(GameSessionTest, RankingsAreGroupedByDifficulty) {
    MockRandom random(5);
    FakeScoreRepository repo({{"A", "Easy", 4}, {"B", "Hard", 7}, {"C", "Easy", 2}});
    FixedClock clock;
    const GameSession session(random, repo, clock);

    const RankingReport report = session.rankings(); // ゲームを始める前でも呼べる

    EXPECT_FALSE(report.warning.has_value());
    ASSERT_EQ(report.rankings.size(), 3u);
    EXPECT_EQ(report.rankings[0].difficulty, "Easy");
    ASSERT_EQ(report.rankings[0].entries.size(), 2u);
    EXPECT_EQ(report.rankings[0].entries[0].record.player, "C");
    EXPECT_EQ(report.rankings[1].difficulty, "Normal");
    EXPECT_TRUE(report.rankings[1].entries.empty());
    EXPECT_EQ(report.rankings[2].entries.size(), 1u);
}

TEST(GameSessionTest, RankingsReportLoadFailureAsWarning) {
    MockRandom random(5);
    FakeScoreRepository repo;
    repo.failOnLoad = true;
    FixedClock clock;
    const GameSession session(random, repo, clock);

    const RankingReport report = session.rankings();

    EXPECT_TRUE(report.rankings.empty());
    EXPECT_EQ(report.warning.value_or(""), "Could not read past scores: permission denied");
}
