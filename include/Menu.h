#pragma once

#include "Game.h"
#include "InputReader.h"
#include "ConsoleRenderer.h"

/// Управляет базовой партией через консоль, не рассчитывая очки.
class Menu {
public:
    /// Использует объект игры, принадлежащий вызывающему коду.
    explicit Menu(Game& game);
    /// Запускает главное меню; ExitRequested передаётся вызывающему коду.
    void run();
private:
    /// Выводит пункты главного меню.
    void showMainMenu() const;
    /// Выполняет выбранное действие главного меню.
    void handleMainAction(int action);
    /// Запускает новую или сохранённую партию и обрабатывает возврат в меню.
    void runGameSession(bool startNew);
    /// Создаёт новую партию и запускает игровой цикл.
    void newGame();
    /// Загружает сохранённую партию без повторной инициализации.
    void loadGame();
    /// Выполняет игровой цикл и записывает рекорды после завершения.
    void playGame();
    /// Сохраняет текущий снимок в файл.
    void saveGame();
    /// Показывает таблицу рекордов.
    void showHighScores();
    /// Записывает результаты завершённой партии один раз.
    void recordResults();
    bool m_hasCheckpoint = false;
    /// Запрашивает уникальные имена игроков.
    void readPlayers();
    /// Выполняет один ход до записи очков.
    bool playTurn();
    /// Переключает фиксацию выбранных кубиков одним действием.
    void toggleDice();
    /// Показывает правила; перед игрой возвращает согласие продолжить.
    bool showRules(bool beforeGame);
    /// Показывает правила сохранения и ждёт возврата.
    void showSaveRules();
    /// Удаляет файл сохранения только после подтверждения.
    void deleteSave();
    /// Настраивает и сохраняет цвета консоли.
    void configureColors();
    bool m_newRequested = false;
    /// Запрашивает свободную категорию и записывает очки.
    bool chooseCategory();
    Game& m_game;
    InputReader m_reader;
    ConsoleRenderer m_renderer;
};
