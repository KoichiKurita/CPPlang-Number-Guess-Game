#include "RankingDialog.h"
#include "GameWindow.h"
#include "RankingModel.h"

#include "FakeScoreRepository.h"
#include "FixedClock.h"
#include "MockRandom.h"

#include <QAbstractItemModelTester>
#include <QComboBox>
#include <QDateTime>
#include <QLabel>
#include <QPushButton>
#include <QTableView>
#include <QtTest>

namespace {

QString cell(const QAbstractItemModel& model, int row, int column) {
    return model.index(row, column).data().toString();
}

} // namespace

// ランキングのモデルと画面を確かめる
class RankingDialogTest : public QObject {
    Q_OBJECT

private slots:
    void modelProvidesRowsAndHeaders() {
        RankingModel model;
        // モデルの実装が Qt の決まりを守っているかを、変更のたびに自動で検査する
        const QAbstractItemModelTester tester(
            &model, QAbstractItemModelTester::FailureReportingMode::QtTest);

        model.setEntries({{1, {"Ko1", "Easy", 2, FixedClock::kDefault}}, {2, {"Bob", "Easy", 3}}});

        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.columnCount(), 4);
        QCOMPARE(cell(model, 0, RankingModel::Rank), QStringLiteral("1"));
        QCOMPARE(cell(model, 0, RankingModel::Player), QStringLiteral("Ko1"));
        QCOMPARE(cell(model, 0, RankingModel::Attempts), QStringLiteral("2"));
        QCOMPARE(cell(model, 0, RankingModel::Date),
                 QDateTime::fromSecsSinceEpoch(FixedClock::kDefault)
                     .toString(QStringLiteral("yyyy-MM-dd HH:mm")));
        QCOMPARE(cell(model, 1, RankingModel::Date), QStringLiteral("-")); // 日時のない古い記録
        QCOMPARE(model.headerData(RankingModel::Player, Qt::Horizontal).toString(),
                 QStringLiteral("Name"));
    }

    void modelReturnsNothingForInvalidIndex() {
        RankingModel model;
        model.setEntries({{1, {"Ko1", "Easy", 2}}});

        QVERIFY(!model.data(QModelIndex()).isValid());
        QVERIFY(!model.headerData(RankingModel::ColumnCount, Qt::Horizontal).isValid());
        QCOMPARE(model.rowCount(model.index(0, 0)), 0);
    }

    void dialogSwitchesDifficulty() {
        const RankingDialog dialog(
            RankingReport{{{"Easy", {{1, {"Ko1", "Easy", 2}}}}, {"Normal", {}}}, std::nullopt});
        const auto* model = dialog.findChild<QTableView*>(QStringLiteral("rankingTable"))->model();
        const auto* status = dialog.findChild<QLabel*>(QStringLiteral("rankingStatusLabel"));

        QCOMPARE(model->rowCount(), 1);
        QVERIFY(status->text().isEmpty());

        dialog.findChild<QComboBox*>(QStringLiteral("rankingDifficultyBox"))->setCurrentIndex(1);

        QCOMPARE(model->rowCount(), 0);
        QCOMPARE(status->text(), QStringLiteral("No records yet."));
    }

    void rankingButtonOpensSelectedDifficulty() {
        MockRandom random(5);
        FakeScoreRepository repo({{"Bob", "Hard", 7}});
        FixedClock clock;
        GameSession session(random, repo, clock);
        const GameWindow w(session);

        w.findChild<QComboBox*>(QStringLiteral("difficultyBox"))->setCurrentIndex(2); // Hard
        QTest::mouseClick(w.findChild<QPushButton*>(QStringLiteral("rankingButton")),
                          Qt::LeftButton);

        const auto* dialog = w.findChild<RankingDialog*>();
        QVERIFY(dialog != nullptr);
        QVERIFY(dialog->isVisible());
        const auto* model = dialog->findChild<QTableView*>(QStringLiteral("rankingTable"))->model();
        QCOMPARE(cell(*model, 0, RankingModel::Player), QStringLiteral("Bob"));
    }

    void showsWarningWhenScoresCannotBeRead() {
        MockRandom random(5);
        FakeScoreRepository repo;
        repo.failOnLoad = true;
        FixedClock clock;
        const GameSession session(random, repo, clock);
        const RankingDialog dialog(session.rankings());

        QCOMPARE(dialog.findChild<QLabel*>(QStringLiteral("rankingStatusLabel"))->text(),
                 QStringLiteral("Warning: Could not read past scores: permission denied"));
        QVERIFY(!dialog.findChild<QComboBox*>(QStringLiteral("rankingDifficultyBox"))->isEnabled());
    }
};

QTEST_MAIN(RankingDialogTest)
#include "RankingDialogTest.moc"
