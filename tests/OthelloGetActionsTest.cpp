#include <gtest/gtest.h>
#include <algorithm>
#include "../othello/OthelloBoard.h"


TEST(OthelloGetActionsTest, TestGetAllPossibleActions) {
	Piece board[8][8];
	for (auto& row : board) std::fill(std::begin(row), std::end(row), Piece::Empty);
	board[0][1] = Piece::White;
	board[0][2] = Piece::Black;

	OthelloBoard othello;
	othello.setBoard(board);
	const auto actions = othello.getValidActions(Piece::Black);
	ASSERT_EQ(actions.size(), 1u);
	EXPECT_EQ(actions[0], std::make_tuple(0, 0, Piece::Black));
}

// starting position: Black has exactly the four standard opening moves
TEST(OthelloGetActionsTest, OpeningMoves) {
	OthelloBoard othello;
	const std::vector<Action> expected = {
		std::make_tuple(2, 3, Piece::Black),
		std::make_tuple(3, 2, Piece::Black),
		std::make_tuple(4, 5, Piece::Black),
		std::make_tuple(5, 4, Piece::Black),
	};
	EXPECT_EQ(othello.getValidActions(Piece::Black), expected);
}

// A run of opponent pieces that reaches the edge of the board is not a move.
// (Previously the scan read one square past the edge before checking bounds.)
TEST(OthelloGetActionsTest, NoActionWhenRunHitsEdge) {
	Piece board[8][8];
	for (auto& row : board) std::fill(std::begin(row), std::end(row), Piece::Empty);
	board[0][5] = Piece::Black;
	board[0][6] = Piece::White;
	board[0][7] = Piece::White;
	board[7][2] = Piece::Black;
	board[7][1] = Piece::White;
	board[7][0] = Piece::White;

	OthelloBoard othello;
	othello.setBoard(board);
	EXPECT_TRUE(othello.getValidActions(Piece::Black).empty());
}

// A square that captures in several directions is listed once.
TEST(OthelloGetActionsTest, NoDuplicateActions) {
	Piece board[8][8];
	for (auto& row : board) std::fill(std::begin(row), std::end(row), Piece::Empty);
	// (0,0) captures to the right via (0,1) and downward via (1,0)
	board[0][1] = Piece::White;
	board[0][2] = Piece::Black;
	board[1][0] = Piece::White;
	board[2][0] = Piece::Black;

	OthelloBoard othello;
	othello.setBoard(board);
	const auto actions = othello.getValidActions(Piece::Black);
	ASSERT_EQ(actions.size(), 1u);
	EXPECT_EQ(actions[0], std::make_tuple(0, 0, Piece::Black));
}
