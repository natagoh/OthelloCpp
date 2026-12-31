#include <chrono>
#include <memory>
#include "GameManager.h"
#include "../players/AsyncPlayer.h"
#include "../players/HumanPlayer.h"
#include "../players/HeuristicMinimaxPlayer.h"

int main()
{
    // how long the AI may think per move. It searches deeper and deeper until
    // time runs out, and stops early once it has seen the end of every line.
    constexpr auto kAiThinkTime = std::chrono::seconds(10);

    // swap these to change who plays: HumanPlayer, MinimaxPlayer,
    // HeuristicMinimaxPlayer, RandomPlayer.
    // AI players are wrapped in AsyncPlayer so they think on a background thread.
    auto blackPlayer = std::make_unique<HumanPlayer>(Piece::Black);
    auto ai = std::make_unique<HeuristicMinimaxPlayer>(Piece::White, /*ply, unused with a time budget*/ 1);
    ai->setTimeBudget(kAiThinkTime);
    auto whitePlayer = std::make_unique<AsyncPlayer>(std::move(ai));

    GameManager gameManager(std::move(blackPlayer), std::move(whitePlayer));
    gameManager.gameLoop();

    return 0;
}
