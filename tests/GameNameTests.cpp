#include "Game.h"
#include "TestHelpers.h"
#include <string_view>

int main()
{
    static_assert(Game::NAME_BUFFER_SIZE == Player::MAX_NAME_SIZE);
    Game game;
    char exact[Game::NAME_BUFFER_SIZE] = {};
    char tooLong[Game::NAME_BUFFER_SIZE + 1] = {};
    for (std::size_t i = 0; i + 1 < sizeof exact; ++i)
    {
        exact[i] = 'a';
        tooLong[i] = 'a';
    }
    tooLong[sizeof exact - 1] = 'b';
    check(!game.addPlayer(nullptr), "nullptr rejected");
    check(!game.addPlayer(""), "empty name rejected");
    check(!game.addPlayer("   "), "spaces rejected");
    check(!game.addPlayer("bad\nname"), "line break rejected");
    check(!game.addPlayer("bad\rname"), "carriage return rejected");
    check(!game.addPlayer(" name"), "leading space rejected");
    check(!game.addPlayer("name "), "trailing space rejected");
    check(!game.addPlayer(tooLong), "long name rejected");
    check(game.getPlayerCount() == 0, "rejection leaves count unchanged");
    check(game.addPlayer(exact), "maximum length accepted");
    check(std::string_view(game.getPlayerName(0)) == exact, "name not truncated");
    check(!game.addPlayer(exact), "duplicate rejected");
    check(!game.addPlayer(tooLong), "long name sharing prefix rejected");
    check(game.addPlayer("Полина"), "Cyrillic accepted");
    check(game.getPlayerCount() == 2, "two valid players");
    return reportResults("GameNameTests");
}
