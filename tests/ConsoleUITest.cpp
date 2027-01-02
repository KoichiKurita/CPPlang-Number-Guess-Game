#include "ui/ConsoleUI.h"
#include "ui/LocalTime.h"
#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <variant>

// std::istringstream / std::ostringstream を注入して ConsoleUI を検証する
class ConsoleUITest : public ::testing::Test {
protected:
    void setInput(const std::string& text) { in_.str(text); }
    std::string output() const { return out_.str(); }

    std::istringstream in_;
    std::ostringstream out_;
    ConsoleUI ui_{in_, out_};
};

TEST_F(ConsoleUITest, SelectMenuRetriesUntilValid) {
    setInput("9\n\nabc\n2\n");

    const MenuChoice choice = ui_.selectMenu();

    ASSERT_TRUE(std::holds_alternative<Difficulty>(choice));
    EXPECT_EQ(std::get<Difficulty>(choice).name, "Normal");
    EXPECT_NE(output().find("Please choose 1 to 4."), std::string::npos);
}

TEST_F(ConsoleUITest, SelectMenuReturnsShowRanking) {
    setInput("4\n");

    EXPECT_TRUE(std::holds_alternative<ShowRanking>(ui_.selectMenu()));
}

TEST_F(ConsoleUITest, SelectMenuShowsRangeAndLimit) {
    setInput("1\n");
    ui_.selectMenu();

    EXPECT_NE(output().find("1: Easy (1-10, 6 tries)\n"
                            "2: Normal (1-50, 9 tries)\n"
                            "3: Hard (1-100, 10 tries)\n"
                            "4: Ranking\n"),
              std::string::npos);
}

TEST_F(ConsoleUITest, InputGuessRetriesOnInvalidInput) {
    setInput("abc\n5abc\n0\n\n7\n");

    EXPECT_EQ(ui_.inputGuess(Difficulty::Easy()), 7);

    const std::string out = output();
    EXPECT_NE(out.find("Invalid input. Digits only."), std::string::npos);
    EXPECT_NE(out.find("Out of range."), std::string::npos);
    EXPECT_NE(out.find("Please enter a number."), std::string::npos);
}

TEST_F(ConsoleUITest, InputGuessShowsRangeInPrompt) {
    setInput("10\n");
    ui_.inputGuess(Difficulty::Normal());

    EXPECT_NE(output().find("Guess (1-50): "), std::string::npos);
}

// 修正前は無限ループしていたケースの回帰テスト
TEST_F(ConsoleUITest, ThrowsInputClosedOnEof) {
    setInput("abc\n"); // 不正入力の後に EOF

    EXPECT_THROW(ui_.inputGuess(Difficulty::Easy()), InputClosedError);
}

TEST_F(ConsoleUITest, RejectsTooLongLine) {
    setInput(std::string(1000, '1') + "\n3\n");

    EXPECT_EQ(ui_.inputGuess(Difficulty::Easy()), 3);
    EXPECT_NE(output().find("Please enter a number."), std::string::npos);
}

TEST_F(ConsoleUITest, HandleEventPrintsMessages) {
    ui_.handleEvent(TooSmall{5});
    ui_.handleEvent(TooLarge{4});
    ui_.handleEvent(Correct{4});
    ui_.handleEvent(GameOver{7, 6});

    EXPECT_EQ(output(), "Too small. Attempts left: 5\n"
                        "Too large. Attempts left: 4\n"
                        "Correct! Attempts: 4\n"
                        "Game over! The answer was 7.\n");
}

// ---- プレイヤー名 ----
TEST_F(ConsoleUITest, InputPlayerNameRetriesUntilValid) {
    setInput("\n=1+1\n" + std::string(17, 'a') + "\nKo1\n");

    EXPECT_EQ(ui_.inputPlayerName(), "Ko1");

    const std::string out = output();
    EXPECT_NE(out.find("Please enter a name."), std::string::npos);
    EXPECT_NE(out.find("Name must start with a letter or digit."), std::string::npos);
    EXPECT_NE(out.find("Name is too long."), std::string::npos);
}

TEST_F(ConsoleUITest, InputPlayerNameThrowsOnEof) {
    setInput("");

    EXPECT_THROW(ui_.inputPlayerName(), InputClosedError);
}

// ---- 結果表示 ----
TEST_F(ConsoleUITest, ShowBestScoreForNewRecord) {
    ui_.showBestScore(ScoreRecord{"Ko1", "Easy", 3}, true);

    EXPECT_EQ(output(), "New record! Best for Easy: 3 attempts by Ko1\n");
}

TEST_F(ConsoleUITest, ShowBestScoreForExistingRecord) {
    ui_.showBestScore(ScoreRecord{"Bob", "Hard", 5}, false);

    EXPECT_EQ(output(), "Best for Hard: 5 attempts by Bob\n");
}

TEST_F(ConsoleUITest, ShowWarningPrefixesMessage) {
    ui_.showWarning("disk full");

    EXPECT_EQ(output(), "Warning: disk full\n");
}

// ---- もう一度遊ぶか ----
TEST_F(ConsoleUITest, AskPlayAgainRetriesUntilYesOrNo) {
    setInput("\nmaybe\nYes\nn\n");

    EXPECT_TRUE(ui_.askPlayAgain());
    EXPECT_FALSE(ui_.askPlayAgain());
    EXPECT_EQ(output(), "Play again? (y/n): Please enter y or n.\n"
                        "Play again? (y/n): Please enter y or n.\n"
                        "Play again? (y/n): "
                        "Play again? (y/n): ");
}

TEST_F(ConsoleUITest, AskPlayAgainThrowsOnEof) {
    setInput("");

    EXPECT_THROW(ui_.askPlayAgain(), InputClosedError);
}

// ---- ランキング ----
TEST_F(ConsoleUITest, ShowRankingAlignsColumns) {
    ui_.showRanking("Easy", {{1, {"Ko1", "Easy", 3}}, {10, {"ABCDEFGHIJKLMNOP", "Easy", 12}}});

    EXPECT_EQ(output(), "\n--- Ranking: Easy ---\n"
                        " 1. Ko1                3 attempts  -\n"
                        "10. ABCDEFGHIJKLMNOP  12 attempts  -\n");
}

TEST_F(ConsoleUITest, ShowRankingWithLocalTime) {
    ui_.showRanking("Easy", {{1, {"Ko1", "Easy", 3, 1793716507}}});

    EXPECT_NE(output().find("attempts  " + formatLocalTime(1793716507) + "\n"), std::string::npos);
}

TEST_F(ConsoleUITest, ShowRankingWithoutRecords) {
    ui_.showRanking("Hard", {});

    EXPECT_EQ(output(), "\n--- Ranking: Hard ---\nNo records yet.\n");
}
