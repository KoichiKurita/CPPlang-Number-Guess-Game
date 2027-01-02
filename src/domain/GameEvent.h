#pragma once
#include <variant>

// 不正解（答えより小さい／大きい）。attemptsLeft は、あと何回予想できるか
struct TooSmall {
    int attemptsLeft;
};
struct TooLarge {
    int attemptsLeft;
};
// 正解。attempts は、正解までにかかった回数
struct Correct {
    int attempts;
};
// 上限の回数まで予想しても当たらなかった。answer で答えを知らせる
struct GameOver {
    int answer;
    int attempts;
};

using GameEvent = std::variant<TooSmall, TooLarge, Correct, GameOver>;
