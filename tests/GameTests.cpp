#include "Game.h"
#include <iostream>
#include <string_view>

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}

void start(Game& game, std::size_t count) {
    const char* names[] = {"Анна", "Борис", "C", "D", "E", "F"};
    for (std::size_t i = 0; i < count; ++i) {
        check(game.addPlayer(names[i]), "add player");
    }
    check(game.startNewGame(), "start");
}

bool same(const GameState& a, const GameState& b) {
    if (a.playerCount != b.playerCount || a.currentPlayerIndex != b.currentPlayerIndex ||
        a.roundNumber != b.roundNumber || a.rollNumber != b.rollNumber) return false;
    for (std::size_t p = 0; p < a.playerCount; ++p) {
        if (std::string_view(a.playerNames[p]) != b.playerNames[p]) return false;
        for (int c = 0; c < CATEGORY_COUNT; ++c) {
            if (a.playerScores[p][c] != b.playerScores[p][c] ||
                a.categoryFilled[p][c] != b.categoryFilled[p][c]) return false;
        }
    }
    for (std::size_t d = 0; d < Game::DICE_COUNT; ++d) {
        if (a.diceValues[d] != b.diceValues[d] || a.heldFlags[d] != b.heldFlags[d]) return false;
    }
    return true;
}

void testFullGame(std::size_t count) {
    Game game;
    check(!game.startNewGame(), "empty start rejected");
    check(!game.rollDice(), "roll before start rejected");
    start(game, count);
    check(!game.startNewGame(), "second start rejected");
    check(!game.addPlayer("extra"), "adding during game rejected");
    check(!game.setDieHeld(0, true), "hold before roll rejected");
    check(!game.commitScore(Category::Ones), "score before roll rejected");
    for (int round = 1; round <= Game::ROUND_COUNT; ++round) {
        for (std::size_t p = 0; p < count; ++p) {
            check(game.getRoundNumber() == round && game.getCurrentPlayerIndex() == p, "turn order");
            check(game.getRollNumber() == 0 && !game.isDieHeld(0), "turn reset");
            check(game.rollDice(), "first roll");
            const int held = game.getDieValue(0);
            check(held >= 1 && held <= 6, "die range");
            check(game.setDieHeld(0, true), "hold");
            check(!game.setDieHeld(Game::DICE_COUNT, true), "invalid die");
            check(game.rollDice() && game.getDieValue(0) == held, "second roll preserves held");
            check(game.rollDice() && game.getDieValue(0) == held, "third roll preserves held");
            check(!game.canRollAgain() && !game.rollDice(), "fourth roll rejected");
            const auto invalid = static_cast<Category>(-1);
            check(!game.isCategoryFree(invalid) && !game.commitScore(invalid), "invalid category");
            if (round > 1) check(!game.commitScore(Category::Ones), "filled category rejected");
            const auto category = static_cast<Category>(round - 1);
            const int points = game.previewScore(category);
            check(game.commitScore(category), "commit");
            check(game.getCategoryScore(p, category) == points, "score stored");
        }
    }
    check(game.isGameOver(), "game over");
    int maximum = game.getFinalScore(0);
    for (std::size_t p = 1; p < count; ++p) {
        if (game.getFinalScore(p) > maximum) maximum = game.getFinalScore(p);
    }
    for (std::size_t p = 0; p < count; ++p) {
        check(game.isWinner(p) == (game.getFinalScore(p) == maximum), "winner");
        for (int c = 0; c < CATEGORY_COUNT; ++c)
            check(game.getCategoryScore(p, static_cast<Category>(c)) >= 0, "all categories filled");
    }
    check(!game.rollDice() && !game.commitScore(Category::Chance), "finished game immutable");
    game.reset();
    check(game.getPlayerCount() == 0 && game.getRoundNumber() == 0, "reset");
    start(game, 2);
    for (int c = 0; c < CATEGORY_COUNT; ++c)
        check(game.getCategoryScore(0, static_cast<Category>(c)) == -1, "new card empty");
    game.interruptGame();
    check(game.isInterrupted() && !game.rollDice() && !game.commitScore(Category::Chance), "interrupt");
}

void testSnapshot() {
    Game game;
    start(game, 2);
    for (int roll = 0; roll <= Game::MAX_ROLLS; ++roll) {
        if (roll > 0) {
            check(game.rollDice(), "snapshot roll");
            check(game.setDieHeld(0, true), "snapshot hold");
        }
        GameState snapshot{};
        check(game.getState(snapshot), "snapshot");
        Game restored;
        check(restored.restoreState(snapshot), "restore");
        GameState actual{};
        check(restored.getState(actual) && same(snapshot, actual), "exact snapshot");
    }
    GameState before{};
    check(game.getState(before), "before invalid restore");
    GameState bad = before;
    bad.roundNumber = 2;
    bad.categoryFilled[0][0] = true;
    bad.categoryFilled[0][1] = true;
    bad.playerScores[0][0] = 1;
    bad.playerScores[0][1] = 2;
    check(!game.restoreState(bad), "reject uneven filled cards with correct total");
    GameState after{};
    check(game.getState(after) && same(before, after), "rejected state leaves game unchanged");
    bad = before;
    bad.diceValues[0] = 7;
    check(!game.restoreState(bad), "invalid die rejected");
    check(game.getState(after) && same(before, after), "invalid die leaves game unchanged");
}

void testTieAndRepeatedYatzy() {
    Game game;
    start(game, 2);
    GameState state{};
    check(game.getState(state), "tie snapshot");
    state.roundNumber = Game::ROUND_COUNT;
    state.rollNumber = 1;
    for (std::size_t p = 0; p < 2; ++p) {
        for (int c = 0; c < CATEGORY_COUNT - 1; ++c) {
            state.categoryFilled[p][c] = true;
            state.playerScores[p][c] = c == static_cast<int>(Category::Yatzy) ? 50 : 0;
        }
    }
    for (std::size_t d = 0; d < Game::DICE_COUNT; ++d) state.diceValues[d] = 6;
    check(game.restoreState(state), "restore tie setup");
    check(!game.commitScore(Category::Yatzy), "repeated yatzy category rejected");
    check(game.commitScore(Category::Chance), "repeated yatzy scored as chance");
    check(game.getFinalScore(0) == 80, "no extra yatzy bonus");
    check(game.getState(state), "second tie snapshot");
    state.rollNumber = 1;
    for (std::size_t d = 0; d < Game::DICE_COUNT; ++d) state.diceValues[d] = 6;
    check(game.restoreState(state) && game.commitScore(Category::Chance), "finish tie");
    check(game.isGameOver() && game.isWinner(0) && game.isWinner(1), "both winners");
}
}

int main() {
    for (std::size_t n = Game::MIN_PLAYERS; n <= Game::MAX_PLAYERS; ++n) testFullGame(n);
    testSnapshot();
    testTieAndRepeatedYatzy();
    return failures == 0 ? 0 : 1;
}
