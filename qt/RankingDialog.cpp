#include "RankingDialog.h"

#include "RankingModel.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QTableView>
#include <QVBoxLayout>

#include <cstddef>
#include <utility>

RankingDialog::RankingDialog(RankingReport report, int difficultyIndex, QWidget* parent)
    : QDialog(parent), report_(std::move(report)) {

    setWindowTitle(QStringLiteral("Ranking"));

    difficultyBox_ = new QComboBox(this);
    difficultyBox_->setObjectName(QStringLiteral("rankingDifficultyBox"));
    for (const Ranking& ranking : report_.rankings) {
        difficultyBox_->addItem(QString::fromStdString(ranking.difficulty));
    }

    model_ = new RankingModel(this);
    auto* table = new QTableView(this);
    table->setObjectName(QStringLiteral("rankingTable"));
    table->setModel(model_);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setFocusPolicy(Qt::NoFocus);
    table->verticalHeader()->hide();
    // 列の幅を内容に合わせ、残りの幅は名前の列に使う
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(RankingModel::Player, QHeaderView::Stretch);

    statusLabel_ = new QLabel(this);
    statusLabel_->setObjectName(QStringLiteral("rankingStatusLabel"));
    statusLabel_->setWordWrap(true);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(difficultyBox_);
    layout->addWidget(table);
    layout->addWidget(statusLabel_);
    layout->addWidget(buttons);

    connect(difficultyBox_, &QComboBox::currentIndexChanged, this, &RankingDialog::showDifficulty);
    connect(buttons, &QDialogButtonBox::rejected, this, &RankingDialog::reject);

    if (report_.warning) {
        // 読み込めなかったときは、選べる難易度がない
        difficultyBox_->setEnabled(false);
        statusLabel_->setText(
            QStringLiteral("Warning: %1").arg(QString::fromStdString(*report_.warning)));
    } else {
        difficultyBox_->setCurrentIndex(difficultyIndex);
        showDifficulty(difficultyBox_->currentIndex());
    }
    resize(440, 420);
}

void RankingDialog::showDifficulty(int index) {
    if (index < 0) {
        return; // 何も選ばれていない
    }
    const Ranking& ranking = report_.rankings.at(static_cast<std::size_t>(index));
    model_->setEntries(ranking.entries);
    statusLabel_->setText(ranking.entries.empty() ? QStringLiteral("No records yet.") : QString());
}
