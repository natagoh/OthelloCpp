#include "RandomPlayer.h"

RandomPlayer::RandomPlayer(Piece color) : RandomPlayer(color, std::random_device{}()) {}

RandomPlayer::RandomPlayer(Piece color, std::mt19937::result_type seed) : _color(color), _rng(seed) {}

Piece RandomPlayer::getColor() const {
	return _color;
}

std::optional<Action> RandomPlayer::getNextAction(const OthelloBoard& board) {
	const auto actions = board.getValidActions(_color);
	if (actions.empty()) {
		return std::nullopt;
	}

	std::uniform_int_distribution<size_t> pick(0, actions.size() - 1);
	return actions[pick(_rng)];
}
