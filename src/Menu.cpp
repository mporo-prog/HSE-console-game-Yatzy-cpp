#include "Menu.h"
#include "Console.h"
#include "SaveManager.h"
#include "HighScores.h"
#include <filesystem>

#include <iostream>

namespace {
constexpr const char* SAVE_PATH = "yatzy_save.txt";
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
                         "3 — Загрузить игру\n4 — Рекорды\n"
                         "Команды: меню / выход (menu / exit)\n";
            const int action = m_reader.readInt("Действие: ", 1, 4);
            if (action == 2) throw ExitRequested{};
            if (action == 4) {
                showHighScores();
                continue;
            }
            try {
                if (action == 1) newGame();
                else loadGame();
            } catch (const MenuRequested&) {
                m_game.interruptGame();
                std::cout << "Возврат в главное меню. Изменения после последнего сохранения не сохраняются.\n";
            }
        } catch (const MenuRequested&) {
            // Уже в главном меню.
        }
    }
}

void Menu::newGame() {
    m_hasCheckpoint = false;
    m_game.reset();
    readPlayers();
    if (!m_game.startNewGame()) {
        showError("Не удалось начать игру.");
        return;
    }
    playGame();
}

void Menu::loadGame() {
    GameState state{};
    const auto result = SaveManager::load(SAVE_PATH, state);
    if (result != SaveResult::Ok) {
        showError(SaveManager::messageFor(result));
        return;
    }
    if (!m_game.restoreState(state)) {
        showError("Не удалось восстановить партию.");
        return;
    }
    m_hasCheckpoint = true;
    std::cout << "Партия загружена.\n";
    playGame();
}

void Menu::saveGame() {
    GameState state{};
    if (!m_game.getState(state)) {
        showError("Нет активной партии для сохранения.");
        return;
    }
    const auto result = SaveManager::save(state, SAVE_PATH);
    if (result != SaveResult::Ok) {
        showError(SaveManager::messageFor(result));
        return;
    }
    m_hasCheckpoint = true;
    std::cout << "Партия сохранена: " << SAVE_PATH << '\n';
}

void Menu::playGame() {
    while (!m_game.isGameOver()) {
        if (!playTurn()) {
            m_game.interruptGame();
            return;
        }
    }
    m_renderer.showResults(m_game);
    recordResults();
}

void Menu::recordResults() {
    // Погашаем сохранение этой партии до записи рекордов, чтобы её
    // нельзя было завершить повторно из того же файла.
    if (m_hasCheckpoint) {
        std::error_code error;
        std::filesystem::remove(SAVE_PATH, error);
        if (error) {
            showError("Не удалось удалить завершённое сохранение; рекорды не записаны.");
            return;
        }
        m_hasCheckpoint = false;
    }
    HighScores scores;
    if (!scores.load()) {
        showError("Не удалось прочитать таблицу рекордов; прежний файл не изменён.");
        return;
    }
    for (std::size_t i = 0; i < m_game.getPlayerCount(); ++i) {
        if (!scores.addScore(m_game.getPlayerName(i), m_game.getFinalScore(i))) {
            showError("Не удалось добавить результат.");
            return;
        }
    }
    if (!scores.save()) showError("Не удалось записать таблицу рекордов.");
}

void Menu::showHighScores() {
    HighScores scores;
    if (!scores.load()) {
        showError("Не удалось прочитать таблицу рекордов.");
        return;
    }
    std::cout << "Таблица рекордов (топ-10):\n";
    if (scores.getCount() == 0) std::cout << "Пока нет рекордов.\n";
    for (std::size_t i = 0; i < scores.getCount(); ++i) {
        const auto& entry = scores.getTopScores()[i];
        std::cout << i + 1 << ". " << entry.name << ": " << entry.score << '\n';
    }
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
    if (m_game.getRollNumber() == 0 && !m_game.rollDice()) {
        showError("Не удалось выполнить первый бросок.");
        return false;
    }
    while (true) {
        m_renderer.showDice(m_game);
        m_renderer.showScoreCard(m_game);
        if (!m_game.canRollAgain()) {
            std::cout << "Лимит бросков исчерпан. Выберите категорию.\n";
            std::cout << "1 — Записать очки\n2 — Сохранить игру\n";
            if (m_reader.readInt("Действие: ", 1, 2) == 2) saveGame();
            else if (chooseCategory()) return true;
            continue;
        }
        std::cout << "1 — Фиксация кубика\n2 — Переброс\n3 — Записать очки\n4 — Сохранить игру\n";
        const int action = m_reader.readInt("Действие: ", 1, 4);
        if (action == 1) toggleDie();
        else if (action == 2) {
            if (!m_game.rollDice()) showError("Переброс невозможен.");
        } else if (action == 4) saveGame();
        else if (chooseCategory()) return true;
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
