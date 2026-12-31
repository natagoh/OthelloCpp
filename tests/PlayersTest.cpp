#include <gtest/gtest.h>
#include <algorithm>
#include "../othello/Game.h"
#include "../players/HumanPlayer.h"
#include "../players/RandomPlayer.h"

TEST(HumanPlayerTest, WaitsForClick) {
	HumanPlayer human(Piece::Black);
	OthelloBoard board;
	EXPECT_TRUE(human.isHuman());
	EXPECT_FALSE(human.getNextAction(board).has_value());
}

TEST(HumanPlayerTest, LegalClickBecomesMove) {
	HumanPlayer human(Piece::Black);
	OthelloBoard board;
	human.onSquareClicked(2, 3);
	const auto action = human.getNextAction(board);
	ASSERT_TRUE(action.has_value());
	EXPECT_EQ(*action, std::make_tuple(2, 3, Piece::Black));
	// the click is used up
	EXPECT_FALSE(human.getNextAction(board).has_value());
}

TEST(HumanPlayerTest, IllegalClickIsIgnored) {
	HumanPlayer human(Piece::Black);
	OthelloBoard board;
	human.onSquareClicked(0, 0);
	EXPECT_FALSE(human.getNextAction(board).has_value());
}

TEST(RandomPlayerTest, SameSeedSameGame) {
	auto playGame = [](unsigned seed) {
		RandomPlayer black(Piece::Black, seed);
		RandomPlayer white(Piece::White, seed + 1);
		Game game;
		while (!game.isOver()) {
			RandomPlayer& player = game.currentPlayer() == Piece::Black ? black : white;
			game.play(*player.getNextAction(game.board()));
		}
		return game.history();
	};
	EXPECT_EQ(playGame(42), playGame(42));
}

// plays many random games to the end: every move must be legal (play() throws otherwise)
TEST(RandomPlayerTest, PlaysLegalGamesToCompletion) {
	for (unsigned seed = 0; seed < 50; seed++) {
		RandomPlayer black(Piece::Black, seed);
		RandomPlayer white(Piece::White, seed + 1000);
		Game game;
		while (!game.isOver()) {
			RandomPlayer& player = game.currentPlayer() == Piece::Black ? black : white;
			const auto action = player.getNextAction(game.board());
			ASSERT_TRUE(action.has_value());
			ASSERT_NO_THROW(game.play(*action));
		}
		const auto [b, w] = game.board().getScore();
		EXPECT_LE(b + w, 64);
	}
}
