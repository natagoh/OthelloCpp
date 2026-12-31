#include "HumanPlayer.h"

HumanPlayer::HumanPlayer(Piece color) : _color(color) {}

std::optional<Action> HumanPlayer::getNextAction(const OthelloBoard& board) {
	if (!_pendingClick) {
		return std::nullopt;
	}
	const auto [row, col] = *_pendingClick;
	_pendingClick.reset();

	const Action action = std::make_tuple(row, col, _color);
	if (!board.isValidAction(action)) {
		return std::nullopt; // clicked a square that isn't a legal move, keep waiting
	}
	return action;
}

Piece HumanPlayer::getColor() const {
	return _color;
}

bool HumanPlayer::isHuman() const {
	return true;
}

void HumanPlayer::onSquareClicked(int row, int col) {
	_pendingClick = std::make_pair(row, col);
}
