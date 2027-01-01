#pragma once

#include "app/GameSession.h"
#include "app/ports/IClock.h"
#include "app/ports/IGameUI.h"
#include "app/ports/IRandom.h"
#include "app/ports/IScoreRepository.h"

#include <string>

// Console 版のゲーム進行。IGameUI の「入力を待って返る」形のメソッドでループを回し、
// ルールの適用とスコアの保存は GameSession に任せる。
// ゲームが終わるたびに、もう一度遊ぶかを確認する。名前は引き継ぎ、難易度は選び直す。
class GameController {
public:
    GameController(IRandom& random, IScoreRepository& repo, IClock& clock, IGameUI& ui);

    void run();

private:
    // 1ゲームを、難易度の選択から終了まで進める
    void playOneGame(const std::string& player);
    // 難易度が選ばれるまでメニューを繰り返す（ランキングを見たら、メニューに戻る）
    Difficulty chooseDifficulty();
    void showRankings();
    void showReport(const ScoreReport& report);

    GameSession session_;
    IGameUI& ui_;
};
