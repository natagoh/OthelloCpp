#include "MinimaxPlayer.h"
#include <algorithm>
#include <array>
#include <limits>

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

	// evaluate the board state from the perspective of `color`
	float evaluateBoard(const OthelloBoard& othello, const Piece color) {
		Piece board[8][8];
		othello.copyBoard(board);

		float score = 0;
		for (int i = 0; i < 8; i++) {
			for (int j = 0; j < 8; j++) {
				if (board[i][j] == color) {
					score += kBoardWeights[i][j];
				}
			}
		}
		return score;
	}

	// Minimax with alpha-beta pruning. Returns the score of `board` from `me`'s
	// perspective, searching `depth` more moves with `toMove` to play.
	// alpha: best score `me` is already guaranteed elsewhere in the tree
	// beta:  best (lowest) score the opponent is already guaranteed elsewhere
	float search(const OthelloBoard& board, const Piece me, const Piece toMove, const int depth, float alpha, float beta) {
		if (depth <= 0) {
			return evaluateBoard(board, me);
		}

		const auto actions = board.getValidActions(toMove);
		if (actions.empty()) {
			if (board.getValidActions(getOppositeColor(toMove)).empty()) {
				return evaluateBoard(board, me); // game over
			}
			// pass: the other player moves, costs one ply
			return search(board, me, getOppositeColor(toMove), depth - 1, alpha, beta);
		}

		const bool maximizing = toMove == me;
		float best = maximizing ? std::numeric_limits<float>::lowest() : std::numeric_limits<float>::max();
		for (const auto& action : actions) {
			OthelloBoard next = board;
			next.performAction(action);
			const float score = search(next, me, getOppositeColor(toMove), depth - 1, alpha, beta);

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
} // namespace

MinimaxPlayer::MinimaxPlayer(Piece color, int ply) : _color(color), _ply(std::max(1, ply)) {}

Piece MinimaxPlayer::getColor() const {
	return _color;
}

std::optional<Action> MinimaxPlayer::getNextAction(const OthelloBoard& board) {
	const auto actions = board.getValidActions(_color);
	if (actions.empty()) {
		return std::nullopt;
	}

	// first move with the strictly highest score wins ties
	float alpha = std::numeric_limits<float>::lowest();
	const float beta = std::numeric_limits<float>::max();
	auto bestAction = actions[0];
	for (const auto& action : actions) {
		OthelloBoard next = board;
		next.performAction(action);
		const float score = search(next, _color, getOppositeColor(_color), _ply - 1, alpha, beta);
		if (score > alpha) {
			alpha = score;
			bestAction = action;
		}
	}
	return bestAction;
}
