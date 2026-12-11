#include "Console.h"
#include "Menu.h"

/// Настраивает консоль, запускает меню и обрабатывает штатный выход.
int main() {
    Console::initialize();
    Game game;
    Menu menu(game);
    try {
        menu.run();
    } catch (const ExitRequested&) {
        Console::setBaseColor(ConsoleColor::Default);
        return 0;
    }
    return 0;
}
