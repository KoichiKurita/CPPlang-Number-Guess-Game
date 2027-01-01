#include "ui/ConsoleUI.h"

#include "app/Messages.h"
#include "domain/InputParser.h"
#include "domain/PlayerName.h"

#include <array>
#include <cstddef>
#include <iostream>
#include <type_traits>
#include <variant>

namespace {

// 入力行の最大長。極端に長い入力を数値として扱わないための上限。
constexpr std::size_t kMaxLineLength = 256;

} // namespace

ConsoleUI::ConsoleUI() : ConsoleUI(std::cin, std::cout) {}

ConsoleUI::ConsoleUI(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

std::string ConsoleUI::readLine() {
    std::string line;
    if (!std::getline(in_, line)) {
        throw InputClosedError{};
    }
    if (line.size() > kMaxLineLength) {
        line.clear(); // 長すぎる入力は破棄して「空入力」として扱う
    }
    return line;
}

std::string ConsoleUI::inputPlayerName() {
    while (true) {
        out_ << "Your name (1-" << kMaxPlayerNameLength << " chars): " << std::flush;
        const NameResult r = parsePlayerName(readLine());

        if (const std::string* name = std::get_if<std::string>(&r)) {
            return *name;
        }
        out_ << toMessage(std::get<NameError>(r)) << "\n";
    }
}

Difficulty ConsoleUI::selectDifficulty() {
    const std::array difficulties{Difficulty::Easy(), Difficulty::Normal(), Difficulty::Hard()};
    while (true) {
        for (std::size_t i = 0; i < difficulties.size(); ++i) {
            const Difficulty& d = difficulties[i];
            out_ << (i + 1) << ": " << d.name << " (" << d.min << "-" << d.max << ", "
                 << d.maxAttempts << " tries)\n";
        }
        out_ << "> " << std::flush;
        if (auto diff = parseDifficulty(readLine())) {
            return *diff;
        }
        out_ << "Please choose 1, 2 or 3.\n";
    }
}

int ConsoleUI::inputGuess(const Difficulty& diff) {
    while (true) {
        out_ << "Guess (" << diff.min << "-" << diff.max << "): " << std::flush;
        const ParseResult r = parseGuess(readLine(), diff);

        if (const int* value = std::get_if<int>(&r)) {
            return *value;
        }
        out_ << toMessage(std::get<InputError>(r)) << "\n";
    }
}

void ConsoleUI::handleEvent(const GameEvent& event) {
    std::visit(
        [&](auto&& e) {
            using T = std::decay_t<decltype(e)>;

            if constexpr (std::is_same_v<T, TooSmall>) {
                out_ << "Too small. Attempts left: " << e.attemptsLeft << "\n";
            } else if constexpr (std::is_same_v<T, TooLarge>) {
                out_ << "Too large. Attempts left: " << e.attemptsLeft << "\n";
            } else if constexpr (std::is_same_v<T, Correct>) {
                out_ << "Correct! Attempts: " << e.attempts << "\n";
            } else if constexpr (std::is_same_v<T, GameOver>) {
                out_ << "Game over! The answer was " << e.answer << ".\n";
            }
        },
        event);
}

void ConsoleUI::showBestScore(const ScoreRecord& best, bool isNewRecord) {
    if (isNewRecord) {
        out_ << "New record! ";
    }
    out_ << "Best for " << best.difficulty << ": " << best.attempts << " attempts by "
         << best.player << "\n";
}

bool ConsoleUI::askPlayAgain() {
    while (true) {
        out_ << "Play again? (y/n): " << std::flush;
        if (const auto answer = parseYesNo(readLine())) {
            return *answer;
        }
        out_ << "Please enter y or n.\n";
    }
}

void ConsoleUI::showWarning(const std::string& message) {
    out_ << "Warning: " << message << "\n";
}
