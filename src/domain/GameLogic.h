#pragma once
#include "domain/GameEvent.h"
#include "domain/GameState.h"
#include <utility>

// 1回予想した結果（次の状態とイベント）を返す純粋関数。引数の状態は変更しない。
inline std::pair<GameState, GameEvent> guess(const GameState& state, int value) {

    // 終わったゲームへの予想は数えず、終わったときと同じ結果を返す
    if (state.finished) {
        if (state.won) {
            return {state, Correct{state.attempts}};
        }
        return {state, GameOver{state.answer, state.attempts}};
    }

    GameState next = state;
    next.attempts++;

    // 最後の 1 回で当てた場合も勝ち（上限の判定より先に、正解かを調べる）
    if (value == state.answer) {
        next.finished = true;
        next.won = true;
        return {next, Correct{next.attempts}};
    }

    if (next.attempts >= state.diff.maxAttempts) {
        next.finished = true;
        return {next, GameOver{state.answer, next.attempts}};
    }

    const int attemptsLeft = state.diff.maxAttempts - next.attempts;
    if (value < state.answer) {
        return {next, TooSmall{attemptsLeft}};
    }
    return {next, TooLarge{attemptsLeft}};
}
