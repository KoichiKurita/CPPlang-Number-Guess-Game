#pragma once
#include "domain/Difficulty.h"

struct GameState {
    Difficulty diff;
    int answer;
    int attempts;
    bool finished;    // 正解した、または上限に達してゲームが終わった
    bool won = false; // 正解して終わった（上限に達して終わった場合は false）
};
