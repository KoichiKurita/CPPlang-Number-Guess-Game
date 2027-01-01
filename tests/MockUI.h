#pragma once
#include "app/ports/IGameUI.h"

#include <cstddef>
#include <optional>
#include <queue>
#include <string>
#include <utility>
#include <vector>

// 決められたプレイヤー名・難易度・予想値を順に返す UI。
// 予想値を使い切ったら、EOF と同じく InputClosedError を投げる。
// 「もう一度遊ぶか」には、既定では「いいえ」と答える（playAgainWith で続けて遊ぶ難易度を指定できる）。
class MockUI : public IGameUI {
public:
    struct BestScoreShown {
        ScoreRecord best;
        bool isNewRecord;
    };

    MockUI(Difficulty diff, std::queue<int> guesses, std::string player = "Ko1")
        : player_(std::move(player)), diff_(std::move(diff)), guesses_(std::move(guesses)) {}

    // ゲームが終わるたびに「はい」と答え、次のゲームで選ぶ難易度を追加する
    void playAgainWith(Difficulty diff) { replays_.push(std::move(diff)); }

    std::string inputPlayerName() override {
        ++nameRequests_;
        return player_;
    }

    // 次に難易度を選ぶ前に、ランキングを1回表示させる
    void openRankingFirst() { openRanking_ = true; }

    MenuChoice selectMenu() override {
        if (openRanking_) {
            openRanking_ = false;
            return ShowRanking{};
        }
        return diff_;
    }

    void showRanking(const std::string& difficulty,
                     const std::vector<RankingEntry>& entries) override {
        rankingsShown_.emplace_back(difficulty, entries.size());
    }

    int inputGuess(const Difficulty& /*diff*/) override {
        if (guesses_.empty()) {
            throw InputClosedError{};
        }
        const int v = guesses_.front();
        guesses_.pop();
        return v;
    }

    void handleEvent(const GameEvent& event) override { events_.push_back(event); }

    void showBestScore(const ScoreRecord& best, bool isNewRecord) override {
        bestScoreShown_ = BestScoreShown{best, isNewRecord};
    }

    bool askPlayAgain() override {
        ++playAgainRequests_;
        if (replays_.empty()) {
            return false;
        }
        diff_ = replays_.front();
        replays_.pop();
        return true;
    }

    void showWarning(const std::string& message) override { warnings_.push_back(message); }

    const std::vector<GameEvent>& events() const { return events_; }
    const std::optional<BestScoreShown>& bestScoreShown() const { return bestScoreShown_; }
    const std::vector<std::string>& warnings() const { return warnings_; }
    // 表示されたランキングの難易度と件数（表示された順）
    const std::vector<std::pair<std::string, std::size_t>>& rankingsShown() const {
        return rankingsShown_;
    }
    int nameRequests() const { return nameRequests_; }
    int playAgainRequests() const { return playAgainRequests_; }

private:
    std::string player_;
    Difficulty diff_;
    std::queue<int> guesses_;
    std::queue<Difficulty> replays_;
    std::vector<GameEvent> events_;
    std::optional<BestScoreShown> bestScoreShown_;
    std::vector<std::string> warnings_;
    std::vector<std::pair<std::string, std::size_t>> rankingsShown_;
    bool openRanking_ = false;
    int nameRequests_ = 0;
    int playAgainRequests_ = 0;
};
