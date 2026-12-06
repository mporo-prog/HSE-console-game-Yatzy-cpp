#include "Console.h"
#include "Menu.h"

int main() {
    Console::initialize();
    Game game;
    Menu menu(game);
    try {
        menu.run();
    } catch (const ExitRequested&) {
        return 0;
    }
    return 0;
}
