// OthelloCpp.cpp : console demo, plays a random game and prints each position.
//

#include "OthelloCpp.h"
#include "OthelloBoard.h"
#include <cstdlib>

using namespace std;

namespace {
	void printActions(const vector<Action>& actions) {
		for (const auto& [row, col, _] : actions) {
			printf("(%d, %d) ", row, col);
		}
		printf("\n");
	}
}

int main()
{
	OthelloBoard othello;
	Piece player = Piece::Black;

	othello.printBoard();
	while (!othello.gameOver()) {
		const auto actions = othello.getValidActions(player);
		printf("player %c moves: ", (char)player);
		printActions(actions);

		if (!actions.empty()) {
			const Action action = actions[rand() % actions.size()];
			othello.performAction(action);
			othello.printBoard();
		}
		player = getOppositeColor(player);
	}

	const auto [black, white] = othello.getScore();
	printf("final score: X %d, O %d\n", black, white);
	return 0;
}
