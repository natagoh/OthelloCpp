#include <gtest/gtest.h>
#include <algorithm>
#include <vector>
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

// ---- HeuristicMinimaxPlayer ----

#include "../players/HeuristicMinimaxPlayer.h"

namespace {
	// exposes evaluate() for testing
	struct HeuristicProbe : HeuristicMinimaxPlayer {
		using HeuristicMinimaxPlayer::HeuristicMinimaxPlayer;
		using HeuristicMinimaxPlayer::evaluate;
	};
}

// the starting position is perfectly balanced, so every component is 0
TEST(HeuristicMinimaxPlayerTest, StartingPositionScoresZero) {
	HeuristicProbe probe(Piece::Black, 1);
	EXPECT_FLOAT_EQ(probe.evaluate(OthelloBoard(), Piece::Black), 0.f);
}

// Black owns the (0,0) corner, White sits next to it on (0,1).
// Worked out by hand from the reference implementation:
//   p = 0 (1 disc each), f = 0 (1 frontier disc each), l = 0 (that corner is taken)
//   d = V[0][0] - V[0][1] = 20 - (-3) = 23
//   c = 25 * (1 - 0) = 25
//   m: Black has 1 move (0,2), White has 0 -> 100 * 1 / 1 = 100
//   score = 801.724 * 25 + 78.922 * 100 + 10 * 23 = 28165.3
TEST(HeuristicMinimaxPlayerTest, HandComputedPosition) {
	const char* rows[8] = {
		"XO......",
		"........",
		"........",
		"........",
		"........",
		"........",
		"........",
		"........",
	};
	const OthelloBoard board = boardFrom(rows);
	HeuristicProbe probe(Piece::Black, 1);
	EXPECT_NEAR(probe.evaluate(board, Piece::Black), 28165.3f, 0.05f);
	EXPECT_NEAR(probe.evaluate(board, Piece::White), -28165.3f, 0.05f);
}

// good for me == equally bad for you, on positions from real (random) games
TEST(HeuristicMinimaxPlayerTest, ScoreIsAntisymmetric) {
	HeuristicProbe probe(Piece::Black, 1);
	RandomPlayer black(Piece::Black, 5), white(Piece::White, 6);
	Game game;
	while (!game.isOver()) {
		const float forBlack = probe.evaluate(game.board(), Piece::Black);
		const float forWhite = probe.evaluate(game.board(), Piece::White);
		EXPECT_NEAR(forBlack, -forWhite, 1e-2f) << "move " << game.moveCount();
		RandomPlayer& p = game.currentPlayer() == Piece::Black ? black : white;
		game.play(*p.getNextAction(game.board()));
	}
}

TEST(HeuristicMinimaxPlayerTest, TakesCornerAndPlaysLegally) {
	OthelloBoard cornerBoard = boardFrom(kCornerPosition);
	for (int ply : {1, 2, 4}) {
		HeuristicMinimaxPlayer player(Piece::Black, ply);
		const auto action = player.getNextAction(cornerBoard);
		ASSERT_TRUE(action.has_value());
		EXPECT_EQ(square(*action), std::make_pair(0, 0)) << "ply " << ply;
	}

	// a full game against itself: every move legal (play() throws otherwise)
	HeuristicMinimaxPlayer black(Piece::Black, 3), white(Piece::White, 3);
	Game game;
	while (!game.isOver()) {
		HeuristicMinimaxPlayer& p = game.currentPlayer() == Piece::Black ? black : white;
		ASSERT_NO_THROW(game.play(*p.getNextAction(game.board())));
	}
}

// ---- endgame solving ----

namespace {
	int emptyCount(const OthelloBoard& b) {
		const auto [x, o] = b.getScore();
		return 64 - x - o;
	}

	// reference: plays every line to the very end, no pruning; score = result then margin
	float exactValue(const OthelloBoard& board, Piece me, Piece toMove) {
		const auto actions = board.getValidActions(toMove);
		if (actions.empty()) {
			if (board.getValidActions(getOppositeColor(toMove)).empty()) {
				const auto [x, o] = board.getScore();
				const int margin = me == Piece::Black ? x - o : o - x;
				return (margin > 0 ? 1e6f : margin < 0 ? -1e6f : 0.f) + margin;
			}
			return exactValue(board, me, getOppositeColor(toMove));
		}
		const bool maximizing = toMove == me;
		float best = maximizing ? std::numeric_limits<float>::lowest() : std::numeric_limits<float>::max();
		for (const auto& action : actions) {
			OthelloBoard next = board;
			next.performAction(action);
			const float v = exactValue(next, me, getOppositeColor(toMove));
			best = maximizing ? std::max(best, v) : std::min(best, v);
		}
		return best;
	}

	float exactValueOfMove(const OthelloBoard& board, const Action& action) {
		OthelloBoard next = board;
		next.performAction(action);
		const Piece me = std::get<2>(action);
		return exactValue(next, me, getOppositeColor(me));
	}

	// positions with exactly `empties` empty squares, from seeded random games
	std::vector<std::pair<OthelloBoard, Piece>> endgamePositions(int empties, unsigned games) {
		std::vector<std::pair<OthelloBoard, Piece>> positions;
		for (unsigned seed = 0; seed < games; seed++) {
			RandomPlayer black(Piece::Black, seed), white(Piece::White, seed + 500);
			Game game;
			while (!game.isOver()) {
				if (emptyCount(game.board()) == empties) {
					positions.push_back({ game.board(), game.currentPlayer() });
					break;
				}
				RandomPlayer& p = game.currentPlayer() == Piece::Black ? black : white;
				game.play(*p.getNextAction(game.board()));
			}
		}
		return positions;
	}
}

TEST(EndgameSolveTest, SearchDepthSwitchesAtThreshold) {
	const auto positions = endgamePositions(12, 1);
	ASSERT_FALSE(positions.empty());
	const OthelloBoard& twelveEmpty = positions[0].first;

	MinimaxPlayer solver(Piece::Black, 4, 12);
	EXPECT_EQ(solver.searchDepth(OthelloBoard()), 4);  // opening: normal depth
	EXPECT_GT(solver.searchDepth(twelveEmpty), 64);    // 12 empties: to the end

	MinimaxPlayer noSolve(Piece::Black, 4);            // solving off by default
	EXPECT_EQ(noSolve.searchDepth(twelveEmpty), 4);
	MinimaxPlayer lowThreshold(Piece::Black, 4, 11);
	EXPECT_EQ(lowThreshold.searchDepth(twelveEmpty), 4);
}

// the solver's move must be exactly as good as the best move found by
// exhaustive search (ties may pick a different, equally good move)
TEST(EndgameSolveTest, SolverPlaysPerfectEndgame) {
	int checked = 0;
	for (int empties : {6, 8}) {
		for (const auto& [board, toMove] : endgamePositions(empties, 6)) {
			const auto actions = board.getValidActions(toMove);
			float best = std::numeric_limits<float>::lowest();
			for (const auto& a : actions) best = std::max(best, exactValueOfMove(board, a));

			MinimaxPlayer plain(toMove, 1, empties);
			HeuristicMinimaxPlayer heuristic(toMove, 1, empties);
			EXPECT_FLOAT_EQ(exactValueOfMove(board, *plain.getNextAction(board)), best);
			EXPECT_FLOAT_EQ(exactValueOfMove(board, *heuristic.getNextAction(board)), best);
			checked++;
		}
	}
	EXPECT_GT(checked, 6);
}

// ---- time budget ----

#include <chrono>
#include <future>
#include <thread>

namespace {
	using Clock = std::chrono::steady_clock;

	double secondsSince(Clock::time_point start) {
		return std::chrono::duration<double>(Clock::now() - start).count();
	}

	bool isLegal(const OthelloBoard& board, Piece me, const Action& action) {
		const auto legal = board.getValidActions(me);
		return std::find(legal.begin(), legal.end(), action) != legal.end();
	}
}

TEST(TimeBudgetTest, ReturnsLegalMoveWithinBudget) {
	HeuristicMinimaxPlayer player(Piece::Black, 1);
	player.setTimeBudget(std::chrono::milliseconds(200));

	const auto start = Clock::now();
	const auto action = player.getNextAction(OthelloBoard());
	const double took = secondsSince(start);

	ASSERT_TRUE(action.has_value());
	EXPECT_TRUE(isLegal(OthelloBoard(), Piece::Black, *action));
	EXPECT_GE(player.lastCompletedDepth(), 2); // the opening is cheap, it gets well past depth 1
	EXPECT_LT(took, 0.2 + 0.3);                 // a little slack for the clock checks
}

// near the end, the budget is way more than needed: it should see the end of
// every line, stop early, and play perfectly
TEST(TimeBudgetTest, StopsEarlyAndSolvesEndgame) {
	int checked = 0;
	for (const auto& [board, toMove] : endgamePositions(8, 6)) {
		const auto actions = board.getValidActions(toMove);
		float best = std::numeric_limits<float>::lowest();
		for (const auto& a : actions) best = std::max(best, exactValueOfMove(board, a));

		HeuristicMinimaxPlayer player(toMove, 1); // no solveEmpties: the budget alone does it
		player.setTimeBudget(std::chrono::seconds(30));
		const auto start = Clock::now();
		const auto action = player.getNextAction(board);
		EXPECT_LT(secondsSince(start), 5.0);
		ASSERT_TRUE(action.has_value());
		EXPECT_FLOAT_EQ(exactValueOfMove(board, *action), best);
		EXPECT_LE(player.lastCompletedDepth(), 2 * 8 + 1); // 8 moves left, maybe a pass before each (cap is 129)
		checked++;
	}
	EXPECT_GT(checked, 3);
}

TEST(TimeBudgetTest, RequestStopEndsSearchEarly) {
	HeuristicMinimaxPlayer player(Piece::Black, 1);
	player.setTimeBudget(std::chrono::seconds(60));
	const OthelloBoard board;

	auto pending = std::async(std::launch::async, [&] { return player.getNextAction(board); });
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	const auto stoppedAt = Clock::now();
	while (pending.wait_for(std::chrono::milliseconds(5)) != std::future_status::ready) {
		player.requestStop();
	}

	EXPECT_LT(secondsSince(stoppedAt), 0.5);
	const auto action = pending.get();
	ASSERT_TRUE(action.has_value());
	EXPECT_TRUE(isLegal(board, Piece::Black, *action));
}

TEST(TimeBudgetTest, FixedDepthUnchangedWithoutBudget) {
	// same answers as before the budget existed, and the depth is reported
	MinimaxPlayer player(Piece::Black, 3);
	player.getNextAction(OthelloBoard());
	EXPECT_EQ(player.lastCompletedDepth(), 3);
}
