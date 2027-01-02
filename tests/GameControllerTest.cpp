#include "app/GameController.h"
#include "FakeScoreRepository.h"
#include "FixedClock.h"
#include "MockRandom.h"
#include "MockUI.h"
#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <utility>
#include <variant>
#include <vector>

TEST(GameControllerTest, PlaysUntilCorrectAndSavesScore) {
    MockRandom random(5);
    FakeScoreRepository repo;
    MockUI ui(Difficulty::Easy(), std::queue<int>({3, 8, 5}), "Alice");

    FixedClock clock;
    GameController controller(random, repo, clock, ui);
    controller.run();

    // UI に通知されたイベントの順序
    const auto& events = ui.events();
    ASSERT_EQ(events.size(), 3u);
    EXPECT_TRUE(std::holds_alternative<TooSmall>(events[0]));
    EXPECT_TRUE(std::holds_alternative<TooLarge>(events[1]));
    ASSERT_TRUE(std::holds_alternative<Correct>(events[2]));
    EXPECT_EQ(std::get<Correct>(events[2]).attempts, 3);

    // スコアがプレイヤー名付きで1回だけ保存される
    ASSERT_EQ(repo.records().size(), 1u);
    EXPECT_EQ(repo.records()[0].player, "Alice");
    EXPECT_EQ(repo.records()[0].difficulty, "Easy");
    EXPECT_EQ(repo.records()[0].attempts, 3);
}

TEST(GameControllerTest, GeneratesAnswerWithinSelectedDifficulty) {
    MockRandom random(42);
    FakeScoreRepository repo;
    MockUI ui(Difficulty::Hard(), std::queue<int>({42}));

    FixedClock clock;
    GameController controller(random, repo, clock, ui);
    controller.run();

    EXPECT_EQ(random.callCount(), 1);
    EXPECT_EQ(random.lastMin(), 1);
    EXPECT_EQ(random.lastMax(), 100);
}

TEST(GameControllerTest, InputClosedMidGamePropagatesAndDoesNotSave) {
    MockRandom random(5);
    FakeScoreRepository repo;
    MockUI ui(Difficulty::Easy(), std::queue<int>({1, 2})); // 正解前に入力が尽きる

    FixedClock clock;
    GameController controller(random, repo, clock, ui);

    EXPECT_THROW(controller.run(), InputClosedError);
    EXPECT_TRUE(repo.records().empty());
}

// ---- 最高記録 ----
TEST(GameControllerTest, FirstPlayIsNewRecord) {
    MockRandom random(5);
    FakeScoreRepository repo;
    MockUI ui(Difficulty::Easy(), std::queue<int>({5}));

    FixedClock clock;
    GameController(random, repo, clock, ui).run();

    ASSERT_TRUE(ui.bestScoreShown().has_value());
    EXPECT_TRUE(ui.bestScoreShown()->isNewRecord);
    EXPECT_EQ(ui.bestScoreShown()->best.attempts, 1);
}

TEST(GameControllerTest, ShowsPreviousBestWhenNotBeaten) {
    MockRandom random(5);
    FakeScoreRepository repo({{"Bob", "Easy", 2}});
    MockUI ui(Difficulty::Easy(), std::queue<int>({1, 2, 5})); // 3回で正解

    FixedClock clock;
    GameController(random, repo, clock, ui).run();

    ASSERT_TRUE(ui.bestScoreShown().has_value());
    EXPECT_FALSE(ui.bestScoreShown()->isNewRecord);
    EXPECT_EQ(ui.bestScoreShown()->best.player, "Bob");
    EXPECT_EQ(ui.bestScoreShown()->best.attempts, 2);
}

TEST(GameControllerTest, BestScoreIsPerDifficulty) {
    MockRandom random(5);
    FakeScoreRepository repo({{"Bob", "Hard", 1}}); // 別の難易度の記録
    MockUI ui(Difficulty::Easy(), std::queue<int>({1, 5}));

    FixedClock clock;
    GameController(random, repo, clock, ui).run();

    ASSERT_TRUE(ui.bestScoreShown().has_value());
    EXPECT_TRUE(ui.bestScoreShown()->isNewRecord);
}

// ---- 保存・読み込みの失敗（ゲームは異常終了させない） ----
TEST(GameControllerTest, SaveFailureShowsWarningInsteadOfCrashing) {
    MockRandom random(5);
    FakeScoreRepository repo;
    repo.failOnSave = true;
    MockUI ui(Difficulty::Easy(), std::queue<int>({5}));

    FixedClock clock;
    EXPECT_NO_THROW(GameController(random, repo, clock, ui).run());

    ASSERT_EQ(ui.warnings().size(), 1u);
    EXPECT_NE(ui.warnings()[0].find("Could not save your score"), std::string::npos);
    EXPECT_FALSE(ui.bestScoreShown().has_value());
}

TEST(GameControllerTest, LoadFailureStillSavesButSkipsBestScore) {
    MockRandom random(5);
    FakeScoreRepository repo;
    repo.failOnLoad = true;
    MockUI ui(Difficulty::Easy(), std::queue<int>({5}));

    FixedClock clock;
    EXPECT_NO_THROW(GameController(random, repo, clock, ui).run());

    EXPECT_EQ(repo.records().size(), 1u); // 保存はできている
    ASSERT_EQ(ui.warnings().size(), 1u);
    EXPECT_NE(ui.warnings()[0].find("Could not read past scores"), std::string::npos);
    EXPECT_FALSE(ui.bestScoreShown().has_value()); // 比較できないので表示しない
}

// ゲームオーバーになったら、記録を表示せず、保存もせずに終了する
TEST(GameControllerTest, StopsAtGameOverWithoutSavingScore) {
    MockRandom random(5);
    FakeScoreRepository repo;
    MockUI ui(Difficulty::Easy(), std::queue<int>({1, 2, 3, 4, 6, 7, 5})); // 7 回目は届かない

    FixedClock clock;
    GameController controller(random, repo, clock, ui);
    controller.run();

    const auto& events = ui.events();
    ASSERT_EQ(events.size(), 6u);
    ASSERT_TRUE(std::holds_alternative<GameOver>(events.back()));
    EXPECT_EQ(std::get<GameOver>(events.back()).answer, 5);
    EXPECT_TRUE(repo.records().empty());
    EXPECT_FALSE(ui.bestScoreShown().has_value());
}

// ---- 続けて遊ぶ ----
TEST(GameControllerTest, PlaysAgainWithSamePlayerAndNewDifficulty) {
    MockRandom random(5);
    FakeScoreRepository repo;
    MockUI ui(Difficulty::Easy(), std::queue<int>({5, 3, 5}), "Alice"); // 1 回で正解 → 2 回で正解
    ui.playAgainWith(Difficulty::Hard());

    FixedClock clock;
    GameController(random, repo, clock, ui).run();

    EXPECT_EQ(ui.nameRequests(), 1); // 名前は最初の 1 回だけ聞く
    EXPECT_EQ(ui.playAgainRequests(), 2);
    EXPECT_EQ(random.callCount(), 2); // ゲームごとに答えを決め直す
    ASSERT_EQ(repo.records().size(), 2u);
    EXPECT_EQ(repo.records()[0].player, "Alice");
    EXPECT_EQ(repo.records()[0].difficulty, "Easy");
    EXPECT_EQ(repo.records()[0].attempts, 1);
    EXPECT_EQ(repo.records()[1].player, "Alice");
    EXPECT_EQ(repo.records()[1].difficulty, "Hard");
    EXPECT_EQ(repo.records()[1].attempts, 2); // 回数は前のゲームから引き継がない
}

TEST(GameControllerTest, CanPlayAgainAfterGameOver) {
    MockRandom random(5);
    FakeScoreRepository repo;
    MockUI ui(Difficulty::Easy(), std::queue<int>({1, 1, 1, 1, 1, 1, 5})); // ゲームオーバー → 正解
    ui.playAgainWith(Difficulty::Easy());

    FixedClock clock;
    GameController(random, repo, clock, ui).run();

    ASSERT_EQ(ui.events().size(), 7u);
    EXPECT_TRUE(std::holds_alternative<GameOver>(ui.events()[5]));
    EXPECT_TRUE(std::holds_alternative<Correct>(ui.events()[6]));
    EXPECT_EQ(repo.records().size(), 1u);
}

// 2 ゲーム目の途中で入力が閉じられても、1 ゲーム目の記録は残る
TEST(GameControllerTest, InputClosedInSecondGameKeepsFirstScore) {
    MockRandom random(5);
    FakeScoreRepository repo;
    MockUI ui(Difficulty::Easy(), std::queue<int>({5, 1}));
    ui.playAgainWith(Difficulty::Easy());

    FixedClock clock;
    GameController controller(random, repo, clock, ui);

    EXPECT_THROW(controller.run(), InputClosedError);
    EXPECT_EQ(repo.records().size(), 1u);
}

// ---- ランキング ----
TEST(GameControllerTest, ShowsRankingsThenReturnsToMenu) {
    MockRandom random(5);
    FakeScoreRepository repo({{"Bob", "Hard", 3}});
    MockUI ui(Difficulty::Easy(), std::queue<int>({5}));
    ui.openRankingFirst();

    FixedClock clock;
    GameController(random, repo, clock, ui).run();

    const std::vector<std::pair<std::string, std::size_t>> expected{
        {"Easy", 0},
        {"Normal", 0},
        {"Hard", 1},
    };
    EXPECT_EQ(ui.rankingsShown(), expected);
    EXPECT_EQ(repo.records().size(), 2u); // ランキングを見たあと、ゲームを最後まで遊べる
}

TEST(GameControllerTest, RankingLoadFailureShowsWarningAndContinues) {
    MockRandom random(5);
    FakeScoreRepository repo;
    repo.failOnLoad = true;
    MockUI ui(Difficulty::Easy(), std::queue<int>({1, 1, 1, 1, 1, 1})); // ゲームオーバーまで
    ui.openRankingFirst();

    FixedClock clock;
    EXPECT_NO_THROW(GameController(random, repo, clock, ui).run());

    EXPECT_TRUE(ui.rankingsShown().empty());
    ASSERT_EQ(ui.warnings().size(), 1u);
    EXPECT_EQ(ui.events().size(), 6u);
}
