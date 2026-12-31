#include <gtest/gtest.h>
#include <algorithm>
#include "../othello/OthelloBoard.h"
#include "../players/MinimaxPlayer.h"

namespace {
	// builds a board from 8 rows of '.', 'X' (black), 'O' (white), 'b' (new black), 'w' (new white)
	OthelloBoard boardFrom(const char* rows[8]) {
		Piece board[8][8];
		for (int i = 0; i < 8; i++) {
			for (int j = 0; j < 8; j++) {
				switch (rows[i][j]) {
				case 'X': board[i][j] = Piece::Black; break;
				case 'O': board[i][j] = Piece::White; break;
				case 'b': board[i][j] = Piece::NewBlack; break;
				case 'w': board[i][j] = Piece::NewWhite; break;
				default:  board[i][j] = Piece::Empty; break;
				}
			}
		}
		OthelloBoard othello;
		othello.setBoard(board);
		return othello;
	}

	std::pair<int, int> square(const Action& action) {
		return { std::get<0>(action), std::get<1>(action) };
	}
}

// Black can take the (0,0) corner or play (2,3). The corner is clearly better,
// but only if the newly placed piece is counted when scoring.
const char* kCornerPosition[8] = {
	".OX.....",
	"........",
	"........",
	"...O....",
	"...X....",
	"........",
	"........",
	"........",
};

TEST(MinimaxPlayerTest, OnePlyTakesCorner) {
	OthelloBoard othello = boardFrom(kCornerPosition);
	MinimaxPlayer player(Piece::Black, 1);
	const auto action = player.getNextAction(othello);
	ASSERT_TRUE(action.has_value());
	EXPECT_EQ(square(*action), std::make_pair(0, 0));
}

TEST(MinimaxPlayerTest, TwoPlyTakesCorner) {
	OthelloBoard othello = boardFrom(kCornerPosition);
	MinimaxPlayer player(Piece::Black, 2);
	const auto action = player.getNextAction(othello);
	ASSERT_TRUE(action.has_value());
	EXPECT_EQ(square(*action), std::make_pair(0, 0));
}

// Both of Black's moves score negative after White's best reply:
// (3,0) -> -0.29, (3,2) -> -0.15. Starting the search at
// numeric_limits<float>::min() (a tiny positive number) would never
// pick anything and fall back to the first move, (3,0).
TEST(MinimaxPlayerTest, TwoPlyPicksBestWhenAllScoresNegative) {
	const char* rows[8] = {
		"........",
		"..X.....",
		".OO.....",
		"........",
		"........",
		".......O",
		"........",
		"........",
	};
	OthelloBoard othello = boardFrom(rows);
	MinimaxPlayer player(Piece::Black, 2);
	const auto action = player.getNextAction(othello);
	ASSERT_TRUE(action.has_value());
	EXPECT_EQ(square(*action), std::make_pair(3, 2));
}

TEST(MinimaxPlayerTest, ReturnsLegalMove) {
	OthelloBoard othello;
	for (int ply : {1, 2}) {
		MinimaxPlayer player(Piece::Black, ply);
		const auto action = player.getNextAction(othello);
		ASSERT_TRUE(action.has_value());
		const auto legal = othello.getValidActions((char)Piece::Black);
		EXPECT_NE(std::find(legal.begin(), legal.end(), *action), legal.end());
	}
}

TEST(MinimaxPlayerTest, DoesNotModifyBoard) {
	OthelloBoard othello = boardFrom(kCornerPosition);
	Piece before[8][8];
	othello.copyBoard(before);

	MinimaxPlayer player(Piece::Black, 2);
	player.getNextAction(othello);

	Piece after[8][8];
	othello.copyBoard(after);
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			EXPECT_EQ(after[i][j], before[i][j]) << "at " << i << "," << j;
		}
	}
}

TEST(MinimaxPlayerTest, NoMovesReturnsNullopt) {
	const char* rows[8] = {
		"XX......",
		"........",
		"........",
		"........",
		"........",
		"........",
		"........",
		"........",
	};
	OthelloBoard othello = boardFrom(rows);
	for (int ply : {1, 2}) {
		MinimaxPlayer player(Piece::Black, ply);
		EXPECT_FALSE(player.getNextAction(othello).has_value());
	}
}
