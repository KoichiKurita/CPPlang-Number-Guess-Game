#pragma once

#include <array>
#include <string>

struct Difficulty {
    int min;
    int max;
    std::string name;
    // 予想できる回数の上限。二分探索（範囲の真ん中を答え続ける）なら必ず当てられる回数に、
    // 少し余裕を持たせている（GameLogicTest で、二分探索で必ず勝てることを確かめている）
    int maxAttempts;

    static Difficulty Easy() { return {1, 10, "Easy", 6}; }

    static Difficulty Normal() { return {1, 50, "Normal", 9}; }

    static Difficulty Hard() { return {1, 100, "Hard", 10}; }

    // すべての難易度（易しい順）
    static std::array<Difficulty, 3> All() { return {Easy(), Normal(), Hard()}; }
};
