#include "app/GameController.h"

#include <string>
#include <variant>

GameController::GameController(IRandom& random, IScoreRepository& repo, IClock& clock, IGameUI& ui)
    : session_(random, repo, clock), ui_(ui) {}

void GameController::run() {
    const std::string player = ui_.inputPlayerName();

    bool playing = true;
    while (playing) {
        playOneGame(player);
        playing = ui_.askPlayAgain();
    }
}

void GameController::playOneGame(const std::string& player) {
    session_.start(player, chooseDifficulty());

    while (session_.isPlaying()) {
        const int value = ui_.inputGuess(session_.difficulty());
        const GuessOutcome outcome = session_.submitGuess(value);
        ui_.handleEvent(outcome.event);

        if (outcome.report) {
            showReport(*outcome.report);
        }
    }
}

Difficulty GameController::chooseDifficulty() {
    while (true) {
        const MenuChoice choice = ui_.selectMenu();
        if (const auto* diff = std::get_if<Difficulty>(&choice)) {
            return *diff;
        }
        showRankings();
    }
}

void GameController::showRankings() {
    const RankingReport report = session_.rankings();
    if (report.warning) {
        ui_.showWarning(*report.warning);
    }
    for (const Ranking& ranking : report.rankings) {
        ui_.showRanking(ranking.difficulty, ranking.entries);
    }
}

void GameController::showReport(const ScoreReport& report) {
    for (const auto& warning : report.warnings) {
        ui_.showWarning(warning);
    }
    if (report.best) {
        ui_.showBestScore(*report.best, report.isNewRecord);
    }
}
