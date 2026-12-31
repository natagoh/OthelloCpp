#include <gtest/gtest.h>
#include <stdexcept>
#include "../othello/Game.h"

namespace {
	OthelloBoard emptyBoard() {
		Piece board[8][8];
		for (auto& row : board) std::fill(std::begin(row), std::end(row), Piece::Empty);
		OthelloBoard othello;
		othello.setBoard(board);
		return othello;
	}

	OthelloBoard boardWith(std::initializer_list<std::tuple<int, int, Piece>> pieces) {
		Piece board[8][8];
		for (auto& row : board) std::fill(std::begin(row), std::end(row), Piece::Empty);
		for (const auto& [r, c, p] : pieces) board[r][c] = p;
		OthelloBoard othello;
		othello.setBoard(board);
		return othello;
	}
}

TEST(GameTest, StartsWithBlackToMove) {
	Game game;
	EXPECT_EQ(game.currentPlayer(), Piece::Black);
	EXPECT_EQ(game.moveCount(), 0u);
	EXPECT_EQ(game.history().size(), 1u);
	EXPECT_EQ(game.validActions().size(), 4u);
	EXPECT_FALSE(game.isOver());
}

TEST(GameTest, TurnsAlternateAndHistoryGrows) {
	Game game;
	game.play(std::make_tuple(2, 3, Piece::Black));
	EXPECT_EQ(game.currentPlayer(), Piece::White);
	game.play(std::make_tuple(2, 2, Piece::White));
	EXPECT_EQ(game.currentPlayer(), Piece::Black);

	EXPECT_EQ(game.moveCount(), 2u);
	ASSERT_EQ(game.history().size(), 3u);
	EXPECT_EQ(game.history()[0], OthelloBoard());
	EXPECT_EQ(game.history()[2], game.board());
}

TEST(GameTest, RejectsIllegalMove) {
	Game game;
	EXPECT_THROW(game.play(std::make_tuple(0, 0, Piece::Black)), std::invalid_argument);
	EXPECT_EQ(game.moveCount(), 0u);
}

TEST(GameTest, RejectsMoveOutOfTurn) {
	Game game;
	// (2, 4) is a legal square for White in the opening, but it's Black's turn
	EXPECT_THROW(game.play(std::make_tuple(2, 4, Piece::White)), std::invalid_argument);
	EXPECT_EQ(game.currentPlayer(), Piece::Black);
}

// White has no legal move here but Black does, so the turn passes to Black.
TEST(GameTest, PassesWhenPlayerHasNoMove) {
	const OthelloBoard start = boardWith({
		{0, 0, Piece::Black}, {0, 1, Piece::White},
	});
	Game game(start, Piece::White);
	EXPECT_EQ(game.currentPlayer(), Piece::Black);
}

// After Black's move White still can't move, so Black moves again.
TEST(GameTest, PassesAfterMove) {
	const OthelloBoard start = boardWith({
		{0, 0, Piece::Black}, {0, 1, Piece::White},
		{7, 7, Piece::Black}, {7, 6, Piece::White},
	});
	Game game(start, Piece::Black);
	game.play(std::make_tuple(0, 2, Piece::Black));
	EXPECT_FALSE(game.isOver());
	EXPECT_EQ(game.currentPlayer(), Piece::Black);
}

TEST(GameTest, OverWhenNobodyCanMove) {
	const OthelloBoard start = boardWith({
		{0, 0, Piece::Black}, {0, 1, Piece::White},
	});
	Game game(start, Piece::Black);
	game.play(std::make_tuple(0, 2, Piece::Black));
	EXPECT_TRUE(game.isOver());
	EXPECT_TRUE(game.validActions().empty());
	EXPECT_EQ(emptyBoard().gameOver(), true);
}
