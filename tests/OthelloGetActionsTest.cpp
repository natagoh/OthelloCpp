#include <gtest/gtest.h>
#include "../othello/OthelloBoard.h"


/*
player X turn

   0 1 2 3 4 5 6 7
 0 - w X * * * - -
 1 - - O O O * - -
 2 X - X O O * * -
 3 X X X X O O * *
 4 X X X O O * O -
 5 X O X O O O * *
 6 X O O O O O * -
 7 X X X X X * * -

*/
TEST(OthelloGetActionsTest, TestGetAllPossibleActions) {
	const Piece board[8][8] = {
		{ Piece::Empty, Piece::NewWhite, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
	};

	const Piece expectedBoard[8][8] = {
		{ Piece::Possible, Piece::NewWhite, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
	};

	OthelloBoard othello = OthelloBoard();
	othello.setBoard(board);
	const auto actions = othello.getValidActions((char)Piece::Black);
	othello.enableActionHints(actions);
	othello.printBoard();

	Piece boardAfterAction[8][8];
	othello.copyBoard(boardAfterAction);

	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			EXPECT_EQ(boardAfterAction[i][j], expectedBoard[i][j]);
		}
	}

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
	EXPECT_TRUE(othello.getValidActions((char)Piece::Black).empty());
}

// The most recently placed piece (NewBlack) still anchors moves for Black.
TEST(OthelloGetActionsTest, NewPieceCountsAsAnchor) {
	Piece board[8][8];
	for (auto& row : board) std::fill(std::begin(row), std::end(row), Piece::Empty);
	board[0][2] = Piece::NewBlack;
	board[0][1] = Piece::White;

	OthelloBoard othello;
	othello.setBoard(board);
	const auto actions = othello.getValidActions((char)Piece::Black);
	ASSERT_EQ(actions.size(), 1u);
	EXPECT_EQ(std::get<0>(actions[0]), 0);
	EXPECT_EQ(std::get<1>(actions[0]), 0);
}
