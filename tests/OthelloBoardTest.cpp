#include <gtest/gtest.h>
#include "../othello/OthelloBoard.h"
#include <stdexcept>


TEST(OthelloBoardTest, LastMoveTracksPlacedPiece) {
	OthelloBoard othello;
	EXPECT_FALSE(othello.getLastMove().has_value());

	othello.performAction(std::make_tuple(2, 3, Piece::Black));
	ASSERT_TRUE(othello.getLastMove().has_value());
	EXPECT_EQ(*othello.getLastMove(), std::make_pair(2, 3));

	othello.performAction(std::make_tuple(2, 2, Piece::White));
	EXPECT_EQ(*othello.getLastMove(), std::make_pair(2, 2));
}

TEST(OthelloBoardTest, SetBoardAndClearBoardResetLastMove) {
	OthelloBoard othello;
	othello.performAction(std::make_tuple(2, 3, Piece::Black));

	Piece board[8][8];
	othello.copyBoard(board);
	othello.setBoard(board);
	EXPECT_FALSE(othello.getLastMove().has_value());

	othello.performAction(std::make_tuple(2, 2, Piece::White));
	othello.clearBoard();
	EXPECT_FALSE(othello.getLastMove().has_value());
}

// the board only ever holds Empty / Black / White
TEST(OthelloBoardTest, PerformActionStoresPlainColor) {
	OthelloBoard othello;
	othello.performAction(std::make_tuple(2, 3, Piece::Black));

	Piece board[8][8];
	othello.copyBoard(board);
	EXPECT_EQ(board[2][3], Piece::Black);
	EXPECT_EQ(board[3][3], Piece::Black); // flipped
}


// tests that pieces are getting placed properly
TEST(OthelloBoardTest, TestPerformAction) {
	/**
	 * The case performAction is struggling with:
	 *
	 *	- - - - - - - -
	 *	- - - X - - - -
	 *	- - * X X O - -
	 *	- - - X O X - -
	 *	- - - - X O X -
	 *	- - - - - - O -
	 *	- - - - - - - -
	 *
	 *	- - - - - - - -
	 *	- - - - - - - -
	 *	- - - X - - - -
	 *	- - O X O O - -
	 *	- - - X O X - -
	 *	- - - - X O X -
	 *	- - - - - - O -
	 *	- - - - - - - -
	 *
	**/
	const Piece board[8][8] = {
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Black, Piece::White, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::White, Piece::Black, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::White, Piece::Black, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::White, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
	};

	const Action action = std::make_tuple(3, 2, Piece::White);

	const Piece expectedBoard[8][8] = {
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::White, Piece::White, Piece::White, Piece::White, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::White, Piece::Black, Piece::Empty, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::White, Piece::Black, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::White, Piece::Empty},
		{Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
	};

	OthelloBoard othello = OthelloBoard();
	othello.setBoard(board);
	othello.performAction(action);
	EXPECT_EQ(*othello.getLastMove(), std::make_pair(std::get<0>(action), std::get<1>(action)));

	Piece boardAfterAction[8][8];
	othello.copyBoard(boardAfterAction);

	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			EXPECT_EQ(boardAfterAction[i][j], expectedBoard[i][j]);
		}
	}
}

/**
 *	  0 1 2 3 4 5 6 7
 *	0 X - - - - - - -
 *	1 X X O O - O - -
 *	2 O O X O O O X -
 *	3 X O X X O X - -
 *	4 X X O X X O X -
 *	5 X O X O O X O X
 *	6 X X O O O O X X
 *	7 X X X O O O - b
 *
 *	player O turn
 *
 *	  0 1 2 3 4 5 6 7
 *	0 O w - - - - - -
 *	1 X O O O - O - -
 *	2 O O X O O O X -
 *	3 X O X X O X - -
 *	4 X X O X X O X -
 *	5 X O X O O X O X
 *	6 X X O O O O X X
 *	7 X X X O O O - X
 *
**/
TEST(OthelloBoardTest, TestPerformAction2) {

	const Piece board[8][8] = {
		{ Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Black, Piece::Black, Piece::White, Piece::White, Piece::Empty, Piece::White, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::White, Piece::Empty, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Black, Piece::White, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::White, Piece::Black, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::White, Piece::Black, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::White, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
	};


	const Piece expectedBoard[8][8] = {
		{ Piece::Black, Piece::White, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Black, Piece::White, Piece::White, Piece::White, Piece::Empty, Piece::White, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::White, Piece::Empty, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Black, Piece::White, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::White, Piece::Black, Piece::Empty, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::White, Piece::Black, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::White, Piece::Empty },
		{ Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty },
	};

	const Action action = std::make_tuple(0, 1, Piece::White);

	OthelloBoard othello = OthelloBoard();
	othello.setBoard(board);
	othello.performAction(action);
	EXPECT_EQ(*othello.getLastMove(), std::make_pair(std::get<0>(action), std::get<1>(action)));

	Piece boardAfterAction[8][8];
	othello.copyBoard(boardAfterAction);

	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			EXPECT_EQ(boardAfterAction[i][j], expectedBoard[i][j]);
		}
	}
}

TEST(OthelloBoardTest, PerformActionRejectsIllegalMoves) {
	OthelloBoard othello;
	const OthelloBoard before = othello;
	EXPECT_THROW(othello.performAction(std::make_tuple(0, 0, Piece::Black)), std::invalid_argument); // captures nothing
	EXPECT_THROW(othello.performAction(std::make_tuple(3, 3, Piece::Black)), std::invalid_argument); // occupied
	EXPECT_THROW(othello.performAction(std::make_tuple(8, 0, Piece::Black)), std::invalid_argument); // off board
	EXPECT_THROW(othello.performAction(std::make_tuple(2, 3, Piece::Empty)), std::invalid_argument); // not a color
	EXPECT_EQ(othello, before);
	EXPECT_FALSE(othello.getLastMove().has_value());
}
