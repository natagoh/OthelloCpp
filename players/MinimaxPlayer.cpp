#include "MinimaxPlayer.h"
#include <algorithm>
#include <limits>

namespace {
	std::vector<std::vector<float>> boardWeights{
		{1.01f, -0.43f, 0.38f, 0.07f, 0.00f, 0.42f, -0.20f, 1.02f},
		{-0.27f, -0.74f, -0.16f, -0.14f, -0.13f, -0.25f, -0.65f, -0.39f},
		{0.56f, -0.30f, 0.12f, 0.05f, -0.04f, 0.07f, -0.15f, 0.48f},
		{0.01f, -0.08f, 0.01f, -0.01f, -0.04f, -0.02f, -0.12f, 0.03f},
		{-0.10f, -0.08f, 0.01f, -0.01f, -0.03f, 0.02f, -0.04f, -0.20f},
		{0.59f, -0.23f, 0.06f, 0.01f, 0.04f, 0.06f, -0.19f, 0.35f},
		{-0.06f, -0.55f, -0.18f, -0.08f, -0.15f, -0.31f, -0.82f, -0.58f},
		{0.96f, -0.42f, 0.67f, -0.02f, -0.03f, 0.81f, -0.51f, 1.01f}
	};

	// strips the "new piece" / hint markers so NewBlack counts as Black, etc.
	Piece reducedColor(const Piece p) {
		switch (p) {
		case Piece::NewBlack: return Piece::Black;
		case Piece::NewWhite: return Piece::White;
		case Piece::Possible: return Piece::Empty;
		default: return p;
		}
	}

	// evaluate the board state from the perspective of `color`
	float evaluateBoard(OthelloBoard& othello, const Piece color) {
		Piece board[8][8];
		othello.copyBoard(board);

		float score = 0;
		for (int i = 0; i < 8; i++) {
			for (int j = 0; j < 8; j++) {
				// include the just-placed piece (NewBlack/NewWhite)
				if (reducedColor(board[i][j]) == color) {
					score += boardWeights[i][j];
				}
			}
		}
		return score;
	}

	// TODO: consolidate with Othello Piece utilities
	Piece getOppositeColor(const Piece pieceColor) {
		return pieceColor == Piece::White ? Piece::Black : Piece::White;
	}

	// Opponent turn: the opponent picks the reply that minimizes OUR score.
	// `othello` is a position where it is the opponent's move.
	float minimize(OthelloBoard& othello, const Piece color) {
		const auto actions = othello.getValidActions((char)getOppositeColor(color));
		if (actions.empty()) {
			// opponent has to pass, score the position as it stands
			return evaluateBoard(othello, color);
		}

		float minScore = std::numeric_limits<float>::max();
		for (const auto& action : actions) {
			OthelloBoard next = othello;
			next.performAction(action);
			minScore = std::min(minScore, evaluateBoard(next, color));
		}
		return minScore;
	}

	// Player turn: pick the move whose worst-case opponent reply is best for us (2 ply)
	std::optional<Action> maximize(OthelloBoard& othello, const Piece color) {
		const auto actions = othello.getValidActions((char)color);
		if (actions.empty()) {
			return std::nullopt;
		}

		// lowest(), not min(): min() is the smallest *positive* float
		float maxScore = std::numeric_limits<float>::lowest();
		auto bestAction = actions[0];
		for (const auto& action : actions) {
			OthelloBoard next = othello;
			next.performAction(action);

			const float score = minimize(next, color);
			if (score > maxScore) {
				maxScore = score;
				bestAction = action;
			}
		}
		return bestAction;
	}

	// 1 ply: pick the move with the best immediate score
	std::optional<Action> greedy(OthelloBoard& othello, const Piece color) {
		const auto actions = othello.getValidActions((char)color);
		if (actions.empty()) {
			return std::nullopt;
		}

		float highestScore = std::numeric_limits<float>::lowest();
		auto bestAction = actions[0];
		for (const auto& action : actions) {
			OthelloBoard next = othello;
			next.performAction(action);

			const float score = evaluateBoard(next, color);
			if (score > highestScore) {
				highestScore = score;
				bestAction = action;
			}
		}
		return bestAction;
	}

} // namespace

MinimaxPlayer::MinimaxPlayer(const Piece& color, const int ply) : _color(color), _ply(ply) {}

MinimaxPlayer::~MinimaxPlayer() {}

Piece MinimaxPlayer::getColor() {
	return _color;
}

// returns minimax action
std::optional<Action> MinimaxPlayer::getNextAction(OthelloBoard& othello) {
	if (_ply >= 2) {
		return maximize(othello, _color);
	}
	return greedy(othello, _color);
}
