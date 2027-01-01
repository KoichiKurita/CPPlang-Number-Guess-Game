#pragma once
#include "domain/Difficulty.h"
#include "domain/GameEvent.h"
#include "domain/Ranking.h"
#include "domain/ScoreRecord.h"

#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

// 入力ストリームが閉じられた（EOF: Ctrl+Z / Ctrl+D、パイプ終端など）ことを表す例外。
// UI はこれ以上入力を受け取れないため、ゲームを中断して main まで伝える。
class InputClosedError : public std::runtime_error {
public:
    InputClosedError() : std::runtime_error("input stream closed") {}
};

// メニューで「ランキングを見る」が選ばれた
struct ShowRanking {};

// メニューの選択。難易度が選ばれたら、その難易度でゲームを始める
using MenuChoice = std::variant<Difficulty, ShowRanking>;

class IGameUI {
public:
    virtual ~IGameUI() = default;

    // 有効なプレイヤー名が入力されるまで返らない。入力が閉じられたら InputClosedError を投げる。
    virtual std::string inputPlayerName() = 0;

    // 難易度またはランキングの表示が選ばれるまで返らない。
    // 入力が閉じられたら InputClosedError を投げる。
    virtual MenuChoice selectMenu() = 0;

    // diff の範囲内の値が入力されるまで返らない。入力が閉じられたら InputClosedError を投げる。
    virtual int inputGuess(const Difficulty& diff) = 0;

    virtual void handleEvent(const GameEvent& event) = 0;

    // ゲーム終了後に、その難易度の最高記録を表示する
    virtual void showBestScore(const ScoreRecord& best, bool isNewRecord) = 0;

    // 1つの難易度のランキングを表示する。記録がなければ、ないことを知らせる
    virtual void showRanking(const std::string& difficulty,
                             const std::vector<RankingEntry>& entries) = 0;

    // もう一度遊ぶかを確認する。有効な答えが入力されるまで返らない。
    // 入力が閉じられたら InputClosedError を投げる。
    virtual bool askPlayAgain() = 0;

    // ゲームは続行できるが、利用者に知らせるべき問題（スコアの保存失敗など）
    virtual void showWarning(const std::string& message) = 0;
};
