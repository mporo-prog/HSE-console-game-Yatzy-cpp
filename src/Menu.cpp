#include "Menu.h"
#include "Console.h"
#include "Theme.h"
#include "Text.h"
#include <cctype>
#include "SaveManager.h"
#include "HighScores.h"
#include <filesystem>

#include <iostream>

namespace {
/// Имя файла текущего сохранения.
constexpr const char* SAVE_PATH = "yatzy_save.txt";
/// Выводит сообщение об ошибке цветом роли Error.
void showError(const char* message) {
    Console::printColored(message, Theme::get(ColorRole::Error));
    std::cout << '\n';
}
}

/// Использует объект игры, принадлежащий вызывающему коду.
Menu::Menu(Game& game) : m_game(game) {}

namespace {
/// Выводит номер и название пункта меню в заданном цвете.
void option(int number, const char* text, ColorRole role) {
    Theme::Scope color(role);
    std::cout << number << " — " << text << '\n';
}
/// Напоминает о доступных командах управления.
void commands() {
    Theme::Scope color(ColorRole::Commands);
    std::cout << "Команды: меню / выход (menu / exit)\n";
}
}

/// Запускает главное меню; ExitRequested передаётся вызывающему коду.
void Menu::run() {
    if (!Theme::load()) {
        Theme::reset();
        showError("Не удалось прочитать настройки цветов. Используются стандартные цвета.");
    }
    while (true) {
        try {
            showMainMenu();
            handleMainAction(m_reader.readInt("Действие: ", 1, 8));
        } catch (const MenuRequested&) {
            // Уже в главном меню.
        }
    }
}

/// Выводит пункты главного меню.
void Menu::showMainMenu() const {
    std::cout << "\n============== ЯЦЗЫ ==============\n";
    option(1, "Новая игра", ColorRole::MainMenu);
    option(2, "Загрузить игру", ColorRole::MainMenu);
    option(3, "Таблица рекордов", ColorRole::MainMenu);
    option(4, "Правила игры", ColorRole::MainMenu);
    option(5, "Правила сохранения", ColorRole::MainMenu);
    option(6, "Настройка цветов", ColorRole::MainMenu);
    option(7, "Удалить сохранение", ColorRole::MainMenu);
    option(8, "Выход", ColorRole::MainMenu);
    commands();
}

/// Выполняет выбранное действие главного меню.
void Menu::handleMainAction(int action) {
    switch (action) {
        case 1:
        case 2: runGameSession(action == 1); break;
        case 3: showHighScores(); break;
        case 4: showRules(false); break;
        case 5: showSaveRules(); break;
        case 6: configureColors(); break;
        case 7: deleteSave(); break;
        case 8: throw ExitRequested{};
    }
}

/// Запускает новую или сохранённую партию и обрабатывает возврат в меню.
void Menu::runGameSession(bool startNew) {
    try {
        m_newRequested = false;
        if (startNew) newGame();
        else loadGame();
        while (m_newRequested) {
            m_newRequested = false;
            newGame();
        }
    } catch (const MenuRequested&) {
        if (!m_game.isGameOver()) m_game.interruptGame();
        std::cout << "Возврат в главное меню. Изменения после последнего сохранения не сохраняются.\n";
    }
}

/// Показывает правила; перед игрой возвращает согласие продолжить.
bool Menu::showRules(bool beforeGame) {
    std::cout << "\n============= ПРАВИЛА ИГРЫ =============\n\n"
        "В игре участвуют от 2 до 6 игроков.\n"
        "Партия состоит из 13 раундов. За один ход\n"
        "игрок может бросить пять кубиков до трёх раз,\n"
        "фиксируя нужные кубики и перебрасывая остальные.\n\n"
        "В конце хода игрок выбирает свободную категорию\n"
        "и записывает в неё набранные очки. Если комбинация\n"
        "не соответствует категории, записывается 0.\n"
        "Каждую категорию можно заполнить только один раз.\n\n"
        "В верхней части таблицы суммируются кубики соответствующего значения.\n"
        "Тройка и каре — сумма всех кубиков при наличии не менее трёх или четырёх одинаковых.\n"
        "Фул-хаус (три одинаковых и два других) — 25 очков. Малый стрит\n"
        "(четыре значения подряд) — 30, большой стрит (пять подряд) — 40,\n"
        "Яцзы (пять одинаковых) — 50 очков.\n"
        "Шанс — сумма всех кубиков.\n\n"
        "Если сумма очков верхней части таблицы составляет\n"
        "63 или больше, начисляется бонус в 35 очков.\n\n"
        "Побеждает игрок, набравший наибольшее количество\n"
        "очков по итогам 13 раундов. При равенстве\n"
        "максимального количества очков объявляется ничья.\n\n";
    if (beforeGame) option(1, "Продолжить", ColorRole::MainMenu);
    option(0, "Вернуться в меню", ColorRole::Commands);
    return m_reader.readInt("Действие: ", 0, beforeGame ? 1 : 0) == 1;
}

/// Показывает правила сохранения и ждёт возврата.
void Menu::showSaveRules() {
    std::cout << "\n========== ПРАВИЛА СОХРАНЕНИЯ ==========\n\n"
        "Игрок может сохранить текущую партию во время\n"
        "своего хода. Сохраняются имена игроков, очки,\n"
        "номер раунда, текущий игрок, номер броска,\n"
        "значения кубиков и их фиксация.\n\n"
        "Загрузить сохранённую партию можно из главного\n"
        "меню, даже после закрытия программы.\n\n"
        "Новое сохранение заменяет предыдущее.\n"
        "Удалить сохранённую партию можно из главного меню.\n"
        "Действия после последнего сохранения теряются\n"
        "при выходе из партии.\n\n"
        "После завершения партии результаты игроков автоматически\n"
        "записываются в таблицу рекордов. После успешной записи\n"
        "файл сохранённой партии удаляется.\n\n";
    option(0, "Вернуться в меню", ColorRole::Commands);
    m_reader.readInt("Действие: ", 0, 0);
}

/// Удаляет файл сохранения только после подтверждения.
void Menu::deleteSave() {
    std::error_code error;
    const auto status = std::filesystem::symlink_status(SAVE_PATH, error);
    if (status.type() == std::filesystem::file_type::not_found) {
        std::cout << "Нет сохранённой партии.\n";
        return;
    }
    if (error || !std::filesystem::is_regular_file(status)) {
        showError("Не удалось получить доступ к файлу сохранения.");
        return;
    }
    std::cout << "Удалить сохранённую партию?\nВосстановить её будет невозможно.\n";
    option(1, "Удалить", ColorRole::MainMenu);
    option(0, "Отмена", ColorRole::Commands);
    if (m_reader.readInt("Действие: ", 0, 1) == 0) {
        std::cout << "Удаление отменено.\n";
        return;
    }
    if (!std::filesystem::remove(SAVE_PATH, error) || error) {
        showError("Не удалось удалить сохранение.");
        return;
    }
    m_hasCheckpoint = false;
    std::cout << "Сохранённая партия удалена.\n";
}

/// Настраивает и сохраняет цвета консоли.
void Menu::configureColors() {
    while (true) {
        std::cout << "\n========== НАСТРОЙКА ЦВЕТОВ ==========\n";
        for (std::size_t i = 0; i < Theme::ROLE_COUNT; ++i) {
            const auto role = static_cast<ColorRole>(i);
            Theme::Scope color(role);
            std::cout << i + 1 << " — " << Theme::label(role) << " ("
                      << Theme::colorLabel(static_cast<int>(Theme::get(role))) << ")\n";
        }
        const int resetNumber = static_cast<int>(Theme::ROLE_COUNT) + 1;
        option(resetNumber, "Сбросить цвета", ColorRole::MainMenu);
        option(0, "Вернуться в меню", ColorRole::Commands);
        const int choice = m_reader.readInt("Группа: ", 0, resetNumber);
        if (choice == 0) return;
        if (choice == resetNumber) Theme::reset();
        else {
            const auto role = static_cast<ColorRole>(choice - 1);
            for (int i = 0; i < Theme::COLOR_COUNT; ++i) {
                Console::setColor(static_cast<ConsoleColor>(i));
                std::cout << i + 1 << " — " << Theme::colorLabel(i) << '\n';
                Console::resetColor();
            }
            option(0, "Назад", ColorRole::Commands);
            const int selected = m_reader.readInt("Цвет: ", 0, Theme::COLOR_COUNT);
            if (selected == 0) continue;
            Theme::set(role, static_cast<ConsoleColor>(selected - 1));
        }
        if (Theme::save()) std::cout << "Настройки цветов сохранены.\n";
        else showError("Не удалось сохранить настройки цветов.");
    }
}

/// Создаёт новую партию и запускает игровой цикл.
void Menu::newGame() {
    if (!showRules(true)) return;
    m_hasCheckpoint = false;
    m_game.reset();
    readPlayers();
    if (!m_game.startNewGame()) {
        showError("Не удалось начать игру.");
        return;
    }
    playGame();
}

/// Загружает сохранённую партию без повторной инициализации.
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

/// Сохраняет текущий снимок в файл.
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

/// Выполняет игровой цикл и записывает рекорды после завершения.
void Menu::playGame() {
    while (!m_game.isGameOver()) {
        if (!playTurn()) {
            m_game.interruptGame();
            return;
        }
    }
    m_renderer.showResults(m_game);
    recordResults();
    option(1, "Новая игра", ColorRole::MainMenu);
    option(2, "Главное меню", ColorRole::Commands);
    option(3, "Выход", ColorRole::MainMenu);
    const int action = m_reader.readInt("Действие: ", 1, 3);
    if (action == 3) throw ExitRequested{};
    m_newRequested = action == 1;
}

/// Записывает результаты завершённой партии один раз.
void Menu::recordResults() {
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
    if (!scores.save()) {
        showError("Не удалось записать таблицу рекордов. Сохранение партии оставлено.");
        return;
    }
    std::cout << "Результаты сохранены в таблице рекордов.\n";
    // Только после успешной записи результатов можно удалить сохранение.
    // Повторная запись максимума по имени безопасна даже при сбое удаления.
    if (m_hasCheckpoint) {
        std::error_code error;
        std::filesystem::remove(SAVE_PATH, error);
        if (error) showError("Не удалось удалить завершённое сохранение.");
        else m_hasCheckpoint = false;
    }
}

/// Показывает таблицу рекордов.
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
        const ColorRole rank[] = {ColorRole::First, ColorRole::Second, ColorRole::Third};
        Theme::Scope color(i < 3 ? rank[i] : ColorRole::OtherRecords);
        std::cout << i + 1 << ". " << entry.name << " — " << entry.score << '\n';
    }
    option(0, "Вернуться в меню", ColorRole::Commands);
    m_reader.readInt("Действие: ", 0, 0);
}

/// Запрашивает уникальные имена игроков.
void Menu::readPlayers() {
    const int count = m_reader.readInt("Количество игроков (2–6): ",
        static_cast<int>(Game::MIN_PLAYERS), static_cast<int>(Game::MAX_PLAYERS));
    for (int i = 0; i < count;) {
        char name[Game::NAME_BUFFER_SIZE]{};
        char prompt[] = "Имя игрока 0: ";
        // Номер игрока однозначный (от 1 до 6); меняем символ 0 в шаблоне.
        prompt[sizeof prompt - 4] = static_cast<char>('1' + i);
        m_reader.readLine(prompt, name, sizeof name, ColorRole::Name);
        if (m_game.addPlayer(name)) {
            ++i;
        } else {
            showError("Имя пустое, слишком длинное или уже занято.");
        }
    }
}

/// Выполняет один ход до записи очков.
bool Menu::playTurn() {
    if (m_game.getRollNumber() == 0 && !m_game.rollDice()) {
        showError("Не удалось выполнить первый бросок.");
        return false;
    }
    while (true) {
        std::cout << '\n';
        m_renderer.showScoreCard(m_game);
        m_renderer.showDice(m_game);
        std::cout << "---------------------------------------------------------\n";
        if (!m_game.canRollAgain()) {
            std::cout << "Лимит бросков исчерпан. Выберите категорию.\n";
            option(3, "Записать очки", ColorRole::GameActions);
            option(4, "Сохранить игру", ColorRole::GameActions);
            commands();
            if (m_reader.readInt("Действие: ", 3, 4) == 4) saveGame();
            else if (chooseCategory()) return true;
            continue;
        }
        option(1, "Фиксация кубиков", ColorRole::GameActions);
        option(2, "Переброс", ColorRole::GameActions);
        option(3, "Записать очки", ColorRole::GameActions);
        option(4, "Сохранить игру", ColorRole::GameActions);
        commands();
        const int action = m_reader.readInt("Действие: ", 1, 4);
        if (action == 1) toggleDice();
        else if (action == 2) {
            if (!m_game.rollDice()) showError("Переброс невозможен.");
        } else if (action == 4) saveGame();
        else if (chooseCategory()) return true;
    }
}

namespace {
/// Разбирает номера, проверяет повторы и меняет только локальную копию флагов.
/// При ошибке сообщает причину и возвращает false; состояние игры не изменяется.
bool parseDiceSelection(const char* input, bool (&flags)[Game::DICE_COUNT]) {
    bool selected[Game::DICE_COUNT]{};
    char token[INPUT_BUFFER_SIZE]{};
    bool hasSelection = false;
    bool clearAll = false;
    while (*input) {
        while (*input && std::isspace(static_cast<unsigned char>(*input))) ++input;
        if (!*input) break;
        std::size_t length = 0;
        while (*input && !std::isspace(static_cast<unsigned char>(*input))) {
            if (length + 1 >= sizeof token) return false;
            token[length++] = *input++;
        }
        token[length] = 0;
        int number = 0;
        if (!InputParsing::parseInt(token, number) || number < 0 ||
            number > static_cast<int>(Game::DICE_COUNT) || clearAll ||
            (number == 0 && hasSelection)) {
            showError("Некорректный номер кубика.");
            return false;
        }
        if (number == 0) clearAll = true;
        else {
            const auto index = static_cast<std::size_t>(number - 1);
            if (selected[index]) { showError("Номер кубика повторяется."); return false; }
            selected[index] = true;
            flags[index] = !flags[index];
        }
        hasSelection = true;
    }
    if (!hasSelection) { showError("Введите хотя бы один номер кубика или 0."); return false; }
    if (clearAll) {
        for (auto& held : flags) held = false;
    }
    return true;
}
}

/// Переключает фиксацию выбранных кубиков одним действием.
void Menu::toggleDice() {
    char input[INPUT_BUFFER_SIZE]{};
    m_reader.readLine("Введите номера кубиков через пробел для изменения фиксации (0 — снять все): ", input, sizeof input);
    bool flags[Game::DICE_COUNT]{};
    for (std::size_t i = 0; i < Game::DICE_COUNT; ++i) {
        flags[i] = m_game.isDieHeld(i);
    }
    if (!parseDiceSelection(input, flags)) return;
    if (!m_game.setHeldFlags(flags, Game::DICE_COUNT)) {
        showError("Не удалось изменить фиксацию.");
        return;
    }
    Theme::Scope color(ColorRole::HeldDice);
    bool hasHeld = false;
    for (bool held : flags) if (held) hasHeld = true;
    if (!hasHeld) std::cout << "Все фиксации сняты.\n";
    else {
        std::cout << "Зафиксированы кубики:";
        for (std::size_t i = 0; i < Game::DICE_COUNT; ++i)
            if (flags[i]) std::cout << ' ' << i + 1;
        std::cout << ". Остальные свободны.\n";
    }
}

/// Запрашивает свободную категорию и записывает очки.
bool Menu::chooseCategory() {
    const int choice = m_reader.readInt("Введите номер категории (1–13, 0 — назад): ", 0, CATEGORY_COUNT);
    if (choice == 0) return false;
    const auto category = static_cast<Category>(choice - 1);
    if (!m_game.isCategoryFree(category)) {
        showError("Категория уже занята.");
        return false;
    }
    const int score = m_game.previewScore(category);
    if (!m_game.commitScore(category)) {
        showError("Не удалось записать очки.");
        return false;
    }
    Theme::Scope color(ColorRole::Score);
    std::cout << "В категорию " << getCategoryName(category) << " записано " << score << " очков.\n";
    return true;
}
