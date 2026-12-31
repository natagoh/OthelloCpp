#include <memory>
#include "GameManager.h"
#include "../players/AsyncPlayer.h"
#include "../players/HumanPlayer.h"
#include "../players/MinimaxPlayer.h"

int main()
{
    // how many moves ahead the AI searches
    constexpr int kAiPly = 4;

    // swap these to change who plays: HumanPlayer, MinimaxPlayer, RandomPlayer.
    // AI players are wrapped in AsyncPlayer so they think on a background thread.
    auto blackPlayer = std::make_unique<HumanPlayer>(Piece::Black);
    auto whitePlayer = std::make_unique<AsyncPlayer>(
        std::make_unique<MinimaxPlayer>(Piece::White, kAiPly)
    );

    GameManager gameManager(std::move(blackPlayer), std::move(whitePlayer));
    gameManager.gameLoop();

    return 0;
}
