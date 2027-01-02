#include "RankingModel.h"

#include <QDateTime>

#include <cstddef>
#include <utility>

void RankingModel::setEntries(std::vector<RankingEntry> entries) {
    // この2つの呼び出しの間に変更すると、表（ビュー）が全体を描き直す
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

int RankingModel::rowCount(const QModelIndex& parent) const {
    // 表なので、セルの下に子の行はない
    return parent.isValid() ? 0 : static_cast<int>(entries_.size());
}

int RankingModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant RankingModel::data(const QModelIndex& index, int role) const {
    // 範囲外の行・列や、別のモデルのインデックスには何も返さない
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }

    if (role == Qt::TextAlignmentRole) {
        const bool isNumber = index.column() == Rank || index.column() == Attempts;
        return QVariant::fromValue(Qt::AlignVCenter | (isNumber ? Qt::AlignRight : Qt::AlignLeft));
    }
    if (role != Qt::DisplayRole) {
        return {};
    }

    const RankingEntry& entry = entries_.at(static_cast<std::size_t>(index.row()));
    switch (index.column()) {
        case Rank:     return entry.rank;
        case Player:   return QString::fromStdString(entry.record.player);
        case Attempts: return entry.record.attempts;
        case Date:
            // 保存している UTC の日時を、この PC のタイムゾーンで表示する
            return entry.record.playedAt ? QDateTime::fromSecsSinceEpoch(*entry.record.playedAt)
                                               .toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                                         : QStringLiteral("-");
        default: return {};
    }
}

QVariant RankingModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
        case Rank:     return QStringLiteral("Rank");
        case Player:   return QStringLiteral("Name");
        case Attempts: return QStringLiteral("Attempts");
        case Date:     return QStringLiteral("Date");
        default:       return {};
    }
}
