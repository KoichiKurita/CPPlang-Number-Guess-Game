#pragma once

#include "domain/ScoreRecord.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <vector>

// ランキングに載せる最大の件数
inline constexpr std::size_t kRankingSize = 10;

// ランキングの1行
struct RankingEntry {
    int rank; // 1 から始まる順位。同じ回数なら同じ順位（1 位、2 位、2 位、4 位、…）
    ScoreRecord record;
};

// 指定した難易度の記録を、試行回数の少ない順に最大 limit 件並べる純粋関数。
// 同じ回数の記録は、先に記録されたものを上にする（最高記録の決め方と同じ）。
inline std::vector<RankingEntry> rankScores(const std::vector<ScoreRecord>& records,
                                            std::string_view difficulty,
                                            std::size_t limit = kRankingSize) {
    std::vector<ScoreRecord> sorted;
    std::copy_if(records.begin(), records.end(), std::back_inserter(sorted),
                 [&](const ScoreRecord& r) { return r.difficulty == difficulty; });
    // stable_sort は、同じ回数の記録の順番（記録された順）を保つ
    std::stable_sort(sorted.begin(), sorted.end(), [](const ScoreRecord& a, const ScoreRecord& b) {
        return a.attempts < b.attempts;
    });
    if (sorted.size() > limit) {
        sorted.resize(limit);
    }

    std::vector<RankingEntry> entries;
    entries.reserve(sorted.size());
    for (const ScoreRecord& record : sorted) {
        const bool tied = !entries.empty() && entries.back().record.attempts == record.attempts;
        const int rank = tied ? entries.back().rank : static_cast<int>(entries.size()) + 1;
        entries.push_back({rank, record});
    }
    return entries;
}
