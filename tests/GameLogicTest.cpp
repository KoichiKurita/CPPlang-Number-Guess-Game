#include "domain/GameLogic.h"
#include <gtest/gtest.h>

#include <array>
#include <tuple>
#include <variant>

namespace {

GameState newGame(int answer) {
    return GameState{Difficulty::Easy(), answer, 0, false};
}

} // namespace

TEST(GameLogicTest, TooSmallWhenGuessIsBelowAnswer) {
    auto [next, event] = guess(newGame(5), 3);

    EXPECT_TRUE(std::holds_alternative<TooSmall>(event));
    EXPECT_EQ(next.attempts, 1);
    EXPECT_FALSE(next.finished);
}

TEST(GameLogicTest, TooLargeWhenGuessIsAboveAnswer) {
    auto [next, event] = guess(newGame(5), 8);

    EXPECT_TRUE(std::holds_alternative<TooLarge>(event));
    EXPECT_EQ(next.attempts, 1);
    EXPECT_FALSE(next.finished);
}

TEST(GameLogicTest, CorrectFinishesGameAndReportsAttempts) {
    auto [s1, e1] = guess(newGame(5), 3);
    auto [s2, e2] = guess(s1, 5);

    ASSERT_TRUE(std::holds_alternative<Correct>(e2));
    EXPECT_EQ(std::get<Correct>(e2).attempts, 2);
    EXPECT_TRUE(s2.finished);
}

TEST(GameLogicTest, DoesNotMutateInputState) {
    const GameState before = newGame(5);
    guess(before, 3);

    EXPECT_EQ(before.attempts, 0); // 純粋関数: 引数は変更されない
    EXPECT_FALSE(before.finished);
}

TEST(GameLogicTest, GuessAfterFinishedDoesNotCountAttempt) {
    auto [finished, e1] = guess(newGame(5), 5);
    auto [again, e2] = guess(finished, 1);

    EXPECT_EQ(again.attempts, 1);
    ASSERT_TRUE(std::holds_alternative<Correct>(e2));
    EXPECT_EQ(std::get<Correct>(e2).attempts, 1);
}

// ---- 試行回数の上限 ----
TEST(GameLogicTest, HintReportsAttemptsLeft) {
    auto [s1, e1] = guess(newGame(5), 3); // Easy の上限は 6 回
    auto [s2, e2] = guess(s1, 8);

    ASSERT_TRUE(std::holds_alternative<TooSmall>(e1));
    EXPECT_EQ(std::get<TooSmall>(e1).attemptsLeft, 5);
    ASSERT_TRUE(std::holds_alternative<TooLarge>(e2));
    EXPECT_EQ(std::get<TooLarge>(e2).attemptsLeft, 4);
}

TEST(GameLogicTest, GameOverWhenLimitReached) {
    GameState state = newGame(5);
    GameEvent event = TooSmall{0};
    for (int i = 0; i < Difficulty::Easy().maxAttempts; ++i) {
        std::tie(state, event) = guess(state, 1);
    }

    ASSERT_TRUE(std::holds_alternative<GameOver>(event));
    EXPECT_EQ(std::get<GameOver>(event).answer, 5);
    EXPECT_EQ(std::get<GameOver>(event).attempts, 6);
    EXPECT_TRUE(state.finished);
    EXPECT_FALSE(state.won);
}

TEST(GameLogicTest, CorrectOnLastAttemptWins) {
    GameState state = newGame(5);
    for (int i = 0; i < Difficulty::Easy().maxAttempts - 1; ++i) {
        state = guess(state, 1).first;
    }

    auto [last, event] = guess(state, 5);

    ASSERT_TRUE(std::holds_alternative<Correct>(event));
    EXPECT_EQ(std::get<Correct>(event).attempts, 6);
    EXPECT_TRUE(last.won);
}

TEST(GameLogicTest, GuessAfterGameOverDoesNotCountAttempt) {
    GameState state = newGame(5);
    for (int i = 0; i < Difficulty::Easy().maxAttempts; ++i) {
        state = guess(state, 1).first;
    }

    auto [again, event] = guess(state, 5); // 終わった後に正解しても勝ちにならない

    EXPECT_EQ(again.attempts, 6);
    EXPECT_FALSE(again.won);
    EXPECT_TRUE(std::holds_alternative<GameOver>(event));
}

// 上限の回数が公平であること: どの答えでも、二分探索なら上限以内に必ず当てられる
TEST(GameLogicTest, BinarySearchAlwaysWinsWithinLimit) {
    const std::array difficulties{Difficulty::Easy(), Difficulty::Normal(), Difficulty::Hard()};
    for (const Difficulty& diff : difficulties) {
        for (int answer = diff.min; answer <= diff.max; ++answer) {
            GameState state{diff, answer, 0, false};
            int low = diff.min;
            int high = diff.max;
            while (!state.finished) {
                const int middle = low + ((high - low) / 2);
                auto [next, event] = guess(state, middle);
                if (std::holds_alternative<TooSmall>(event)) {
                    low = middle + 1;
                } else if (std::holds_alternative<TooLarge>(event)) {
                    high = middle - 1;
                }
                state = next;
            }
            EXPECT_TRUE(state.won) << diff.name << ", answer " << answer;
        }
    }
}
