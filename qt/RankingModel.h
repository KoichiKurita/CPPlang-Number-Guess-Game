#pragma once

#include "domain/Ranking.h"

#include <QAbstractTableModel>

#include <cstdint>
#include <vector>

// ランキングを表（QTableView）に渡すためのモデル。
// 表示する文字列の組み立てだけを担当し、並べ替えや順位の計算は domain の rankScores に任せる。
class RankingModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column : std::uint8_t { Rank, Player, Attempts, Date, ColumnCount };

    using QAbstractTableModel::QAbstractTableModel;

    // 表示する内容を入れ替える
    void setEntries(std::vector<RankingEntry> entries);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index,
                                int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation,
                                      int role = Qt::DisplayRole) const override;

private:
    std::vector<RankingEntry> entries_;
};
