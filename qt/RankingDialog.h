#pragma once

#include "app/GameSession.h"

#include <QDialog>

class QComboBox;
class QLabel;
class RankingModel;

// 難易度を切り替えながらランキングを見る画面
class RankingDialog : public QDialog {
    Q_OBJECT

public:
    // difficultyIndex は最初に表示する難易度（易しい順に 0 から）
    explicit RankingDialog(RankingReport report, int difficultyIndex = 0,
                           QWidget* parent = nullptr);

private:
    void showDifficulty(int index);

    RankingReport report_;
    RankingModel* model_ = nullptr;
    QComboBox* difficultyBox_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};
