#include <gtest/gtest.h>
#include <algorithm>
#include "../othello/OthelloBoard.h"
#include "../players/MinimaxPlayer.h"

namespace {
	// builds a board from 8 rows of '.', 'X' (black), 'O' (white)
	OthelloBoard boardFrom(const char* rows[8]) {
		Piece board[8][8];
		for (int i = 0; i < 8; i++) {
			for (int j = 0; j < 8; j++) {
				switch (rows[i][j]) {
				case 'X': board[i][j] = Piece::Black; break;
				case 'O': board[i][j] = Piece::White; break;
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
		const auto legal = othello.getValidActions(Piece::Black);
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

// ---- alpha-beta must choose exactly what a plain (unpruned) minimax chooses ----

#include <limits>
#include "../othello/Game.h"
#include "../players/RandomPlayer.h"

namespace {
	float weightedScore(const OthelloBoard& board, Piece me);

	// reference implementation: full minimax, no pruning, same pass rules
	float plainMinimax(const OthelloBoard& board, Piece me, Piece toMove, int depth) {
		if (depth <= 0) return weightedScore(board, me);
		const auto actions = board.getValidActions(toMove);
		if (actions.empty()) {
			if (board.getValidActions(getOppositeColor(toMove)).empty()) return weightedScore(board, me);
			return plainMinimax(board, me, getOppositeColor(toMove), depth - 1);
		}
		const bool maximizing = toMove == me;
		float best = maximizing ? std::numeric_limits<float>::lowest() : std::numeric_limits<float>::max();
		for (const auto& action : actions) {
			OthelloBoard next = board;
			next.performAction(action);
			const float score = plainMinimax(next, me, getOppositeColor(toMove), depth - 1);
			best = maximizing ? std::max(best, score) : std::min(best, score);
		}
		return best;
	}

	std::optional<Action> plainBestAction(const OthelloBoard& board, Piece me, int ply) {
		const auto actions = board.getValidActions(me);
		if (actions.empty()) return std::nullopt;
		float best = std::numeric_limits<float>::lowest();
		Action bestAction = actions[0];
		for (const auto& action : actions) {
			OthelloBoard next = board;
			next.performAction(action);
			const float score = plainMinimax(next, me, getOppositeColor(me), ply - 1);
			if (score > best) { best = score; bestAction = action; }
		}
		return bestAction;
	}

	// same weights as MinimaxPlayer
	float weightedScore(const OthelloBoard& board, Piece me) {
		static const float w[8][8] = {
			{1.01f, -0.43f, 0.38f, 0.07f, 0.00f, 0.42f, -0.20f, 1.02f},
			{-0.27f, -0.74f, -0.16f, -0.14f, -0.13f, -0.25f, -0.65f, -0.39f},
			{0.56f, -0.30f, 0.12f, 0.05f, -0.04f, 0.07f, -0.15f, 0.48f},
			{0.01f, -0.08f, 0.01f, -0.01f, -0.04f, -0.02f, -0.12f, 0.03f},
			{-0.10f, -0.08f, 0.01f, -0.01f, -0.03f, 0.02f, -0.04f, -0.20f},
			{0.59f, -0.23f, 0.06f, 0.01f, 0.04f, 0.06f, -0.19f, 0.35f},
			{-0.06f, -0.55f, -0.18f, -0.08f, -0.15f, -0.31f, -0.82f, -0.58f},
			{0.96f, -0.42f, 0.67f, -0.02f, -0.03f, 0.81f, -0.51f, 1.01f},
		};
		Piece b[8][8];
		board.copyBoard(b);
		float score = 0;
		for (int i = 0; i < 8; i++)
			for (int j = 0; j < 8; j++)
				if (b[i][j] == me) score += w[i][j];
		return score;
	}
}

TEST(MinimaxPlayerTest, AlphaBetaMatchesPlainMinimax) {
	// positions from a few seeded random games, sampled every few moves
	for (unsigned seed = 0; seed < 4; seed++) {
		RandomPlayer black(Piece::Black, seed), white(Piece::White, seed + 100);
		Game game;
		while (!game.isOver()) {
			if (game.moveCount() % 6 == 0) {
				const Piece me = game.currentPlayer();
				for (int ply = 1; ply <= 4; ply++) {
					MinimaxPlayer player(me, ply);
					EXPECT_EQ(player.getNextAction(game.board()), plainBestAction(game.board(), me, ply))
						<< "seed " << seed << ", move " << game.moveCount() << ", ply " << ply;
				}
			}
			RandomPlayer& p = game.currentPlayer() == Piece::Black ? black : white;
			game.play(*p.getNextAction(game.board()));
		}
	}
}
