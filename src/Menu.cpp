#include "Menu.h"
#include "Console.h"

#include <iostream>

namespace {
void showError(const char* message) {
    Console::printColored(message, ConsoleColor::Red);
    std::cout << '\n';
}
}

Menu::Menu(Game& game) : m_game(game) {}

void Menu::run() {
    while (true) {
        try {
            std::cout << "\n=== Яцзы ===\n1 — Новая игра\n2 — Выход\n"
                         "Команды: меню / выход (menu / exit)\n";
            if (m_reader.readInt("Действие: ", 1, 2) == 2) {
                throw ExitRequested{};
            }
            try {
                newGame();
            } catch (const MenuRequested&) {
                m_game.interruptGame();
                std::cout << "Возврат в главное меню. Партия не сохраняется.\n";
            }
        } catch (const MenuRequested&) {
            // Уже в главном меню: просто показать его снова.
        }
    }
}

void Menu::newGame() {
    m_game.reset();
    readPlayers();
    if (!m_game.startNewGame()) {
        showError("Не удалось начать игру.");
        return;
    }
    while (!m_game.isGameOver()) {
        if (!playTurn()) {
            m_game.interruptGame();
            return;
        }
    }
    m_renderer.showResults(m_game);
}

void Menu::readPlayers() {
    const int count = m_reader.readInt("Количество игроков (2–6): ",
        static_cast<int>(Game::MIN_PLAYERS), static_cast<int>(Game::MAX_PLAYERS));
    for (int i = 0; i < count;) {
        char name[Game::NAME_BUFFER_SIZE]{};
        std::cout << "Игрок " << i + 1 << '\n';
        m_reader.readLine("Имя: ", name, sizeof name);
        if (m_game.addPlayer(name)) {
            ++i;
        } else {
            showError("Имя пустое, слишком длинное или уже занято.");
        }
    }
}

bool Menu::playTurn() {
    std::cout << "\nРаунд " << m_game.getRoundNumber() << '/' << Game::ROUND_COUNT << '\n';
    if (!m_game.rollDice()) {
        showError("Не удалось выполнить первый бросок.");
        return false;
    }
    while (true) {
        m_renderer.showDice(m_game);
        m_renderer.showScoreCard(m_game);
        if (!m_game.canRollAgain()) {
            std::cout << "Лимит бросков исчерпан. Выберите категорию.\n";
            if (chooseCategory()) return true;
            continue;
        }
        std::cout << "1 — Фиксация кубика\n2 — Переброс\n3 — Записать очки\n";
        const int action = m_reader.readInt("Действие: ", 1, 3);
        if (action == 1) toggleDie();
        else if (action == 2) {
            if (!m_game.rollDice()) showError("Переброс невозможен.");
        } else if (chooseCategory()) return true;
    }
}

void Menu::toggleDie() {
    const int number = m_reader.readInt("Номер кубика: ", 1, static_cast<int>(Game::DICE_COUNT));
    const auto index = static_cast<std::size_t>(number - 1);
    if (!m_game.setDieHeld(index, !m_game.isDieHeld(index))) {
        showError("Не удалось изменить фиксацию.");
    }
}

bool Menu::chooseCategory() {
    Category categories[CATEGORY_COUNT]{};
    const auto count = m_game.getFreeCategories(categories, CATEGORY_COUNT);
    if (count == 0) {
        showError("Нет свободных категорий.");
        throw MenuRequested{};
    }
    for (std::size_t i = 0; i < count; ++i) {
        std::cout << i + 1 << " — " << getCategoryName(categories[i])
                  << " (" << m_game.previewScore(categories[i]) << ")\n";
    }
    const int choice = m_reader.readInt("Категория (0 — назад): ", 0, static_cast<int>(count));
    if (choice == 0) return false;
    if (!m_game.commitScore(categories[static_cast<std::size_t>(choice - 1)])) {
        showError("Не удалось записать очки.");
        return false;
    }
    return true;
}
