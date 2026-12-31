#include <memory>
#include "GameManager.h"
#include "../players/HumanPlayer.h"
#include "../players/MinimaxPlayer.h"

int main()
{
    // swap these to change who plays: HumanPlayer, MinimaxPlayer, RandomPlayer
    auto blackPlayer = std::make_unique<HumanPlayer>(Piece::Black);
    auto whitePlayer = std::make_unique<MinimaxPlayer>(Piece::White, 2);

    GameManager gameManager(std::move(blackPlayer), std::move(whitePlayer));
    gameManager.gameLoop();

    return 0;
}
