#include "MinimaxPlayer.h"
#include <algorithm>
#include <array>
#include <limits>
#include <vector>

namespace {
	constexpr std::array<std::array<float, 8>, 8> kBoardWeights{ {
		{1.01f, -0.43f, 0.38f, 0.07f, 0.00f, 0.42f, -0.20f, 1.02f},
		{-0.27f, -0.74f, -0.16f, -0.14f, -0.13f, -0.25f, -0.65f, -0.39f},
		{0.56f, -0.30f, 0.12f, 0.05f, -0.04f, 0.07f, -0.15f, 0.48f},
		{0.01f, -0.08f, 0.01f, -0.01f, -0.04f, -0.02f, -0.12f, 0.03f},
		{-0.10f, -0.08f, 0.01f, -0.01f, -0.03f, 0.02f, -0.04f, -0.20f},
		{0.59f, -0.23f, 0.06f, 0.01f, 0.04f, 0.06f, -0.19f, 0.35f},
		{-0.06f, -0.55f, -0.18f, -0.08f, -0.15f, -0.31f, -0.82f, -0.58f},
		{0.96f, -0.42f, 0.67f, -0.02f, -0.03f, 0.81f, -0.51f, 1.01f},
	} };


	// bigger than any heuristic score, so a won game always beats a "good-looking" one
	constexpr float kWinScore = 1000000.f;

	// deep enough to reach the end of any game: every non-pass move fills a
	// square, and two passes in a row end the game
	constexpr int kSolveDepth = 2 * 64 + 1;

	int emptySquares(const OthelloBoard& board) {
		const auto [black, white] = board.getScore();
		return 64 - black - white;
	}
} // namespace

MinimaxPlayer::MinimaxPlayer(Piece color, int ply, int solveEmpties) :
	_color(color),
	_ply(std::max(1, ply)),
	_solveEmpties(std::max(0, solveEmpties)) {}

int MinimaxPlayer::searchDepth(const OthelloBoard& board) const {
	if (_solveEmpties > 0 && emptySquares(board) <= _solveEmpties) {
		return kSolveDepth;
	}
	return _ply;
}

float MinimaxPlayer::finalScore(const OthelloBoard& board, Piece me) {
	const auto [black, white] = board.getScore();
	const int margin = me == Piece::Black ? black - white : white - black;
	const float result = margin > 0 ? kWinScore : (margin < 0 ? -kWinScore : 0.f);
	return result + static_cast<float>(margin);
}

// exact results only with solving or a time budget, so the plain
// fixed-depth player behaves as it always has
bool MinimaxPlayer::scoresFinishedGames() const {
	return _solveEmpties > 0 || _budget.count() > 0;
}

float MinimaxPlayer::scoreLeaf(const OthelloBoard& board, bool gameOver) const {
	if (gameOver && scoresFinishedGames()) {
		return finalScore(board, _color);
	}
	return evaluate(board, _color);
}

void MinimaxPlayer::setTimeBudget(std::chrono::milliseconds budget) {
	_budget = std::max(std::chrono::milliseconds(0), budget);
}

void MinimaxPlayer::requestStop() {
	_stopRequested = true;
}

int MinimaxPlayer::lastCompletedDepth() const {
	return _lastCompletedDepth;
}

// checking the clock is slow-ish, so only every 1024 positions
bool MinimaxPlayer::outOfTime() const {
	if ((++_nodes & 1023) != 0) {
		return false;
	}
	return _stopRequested.load(std::memory_order_relaxed)
		|| (_hasDeadline && std::chrono::steady_clock::now() >= _deadline);
}

Piece MinimaxPlayer::getColor() const {
	return _color;
}

// sum of the square weights under `me`'s discs
float MinimaxPlayer::evaluate(const OthelloBoard& board, Piece me) const {
	Piece cells[8][8];
	board.copyBoard(cells);

	float score = 0;
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			if (cells[i][j] == me) {
				score += kBoardWeights[i][j];
			}
		}
	}
	return score;
}

// Minimax with alpha-beta pruning. Returns the score of `board` from this
// player's perspective, searching `depth` more moves with `toMove` to play.
// alpha: best score this player is already guaranteed elsewhere in the tree
// beta:  best (lowest) score the opponent is already guaranteed elsewhere
float MinimaxPlayer::search(const OthelloBoard& board, Piece toMove, int depth, float alpha, float beta) const {
	if (_aborted || outOfTime()) {
		_aborted = true;
		return 0.f; // ignored: an aborted search's scores are thrown away
	}

	if (depth <= 0) {
		// (only worth checking for game over when finished games get exact scores)
		const bool gameOver = scoresFinishedGames() && board.gameOver();
		if (!gameOver) {
			_hitDepthLimit = true; // this line goes on past what we searched
		}
		return scoreLeaf(board, gameOver);
	}

	const auto actions = board.getValidActions(toMove);
	if (actions.empty()) {
		if (board.getValidActions(getOppositeColor(toMove)).empty()) {
			return scoreLeaf(board, true); // game over
		}
		// pass: the other player moves, costs one ply
		return search(board, getOppositeColor(toMove), depth - 1, alpha, beta);
	}

	const bool maximizing = toMove == _color;
	float best = maximizing ? std::numeric_limits<float>::lowest() : std::numeric_limits<float>::max();
	for (const auto& action : actions) {
		OthelloBoard next = board;
		next.performAction(action);
		const float score = search(next, getOppositeColor(toMove), depth - 1, alpha, beta);

		if (maximizing) {
			best = std::max(best, score);
			alpha = std::max(alpha, best);
		}
		else {
			best = std::min(best, score);
			beta = std::min(beta, best);
		}
		if (alpha >= beta) {
			break; // the other side would never allow this line, stop looking
		}
	}
	return best;
}

std::optional<Action> MinimaxPlayer::searchRoot(const OthelloBoard& board, const std::vector<Action>& actions, int depth) const {
	// first move with the strictly highest score wins ties
	float alpha = std::numeric_limits<float>::lowest();
	const float beta = std::numeric_limits<float>::max();
	std::optional<Action> bestAction;
	for (const auto& action : actions) {
		OthelloBoard next = board;
		next.performAction(action);
		const float score = search(next, getOppositeColor(_color), depth - 1, alpha, beta);
		if (_aborted) {
			break; // this move's score is incomplete, but the ones before it are fine
		}
		if (score > alpha) {
			alpha = score;
			bestAction = action;
		}
	}
	return bestAction;
}

std::optional<Action> MinimaxPlayer::getNextAction(const OthelloBoard& board) {
	auto actions = board.getValidActions(_color);
	if (actions.empty()) {
		return std::nullopt;
	}

	_stopRequested = false;
	_aborted = false;
	_nodes = 0;
	_hasDeadline = _budget.count() > 0;
	_deadline = std::chrono::steady_clock::now() + _budget;

	if (!_hasDeadline) {
		const int depth = searchDepth(board);
		const auto best = searchRoot(board, actions, depth);
		_lastCompletedDepth = _aborted ? 0 : depth;
		return best.value_or(actions[0]);
	}

	// iterative deepening: each finished depth gives a usable answer, and the
	// next, deeper search replaces it if it finishes in time
	_lastCompletedDepth = 0;
	Action best = actions[0];
	for (int depth = 1; depth <= kSolveDepth; depth++) {
		_hitDepthLimit = false;
		const auto found = searchRoot(board, actions, depth);
		if (found) {
			// even from an unfinished search: it searched the previous best move
			// first, so any move it fully searched and ranked higher is better
			best = *found;
		}
		if (_aborted) {
			break;
		}
		_lastCompletedDepth = depth;
		if (!_hitDepthLimit) {
			break; // every line reached the end of the game: deeper can't change anything
		}
		// search the current best first next time: it is the likeliest best again,
		// and a good first move lets alpha-beta skip more of the rest
		const auto bestIt = std::find(actions.begin(), actions.end(), best);
		std::rotate(actions.begin(), bestIt, bestIt + 1);
	}
	return best;
}
