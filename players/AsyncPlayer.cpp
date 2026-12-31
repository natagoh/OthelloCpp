#include "AsyncPlayer.h"
#include <chrono>
#include <stdexcept>

AsyncPlayer::AsyncPlayer(std::unique_ptr<PlayerInterface> inner) : _inner(std::move(inner)) {
	if (!_inner) {
		throw std::invalid_argument("AsyncPlayer needs a player to wrap");
	}
}

Piece AsyncPlayer::getColor() const {
	return _inner->getColor();
}

AsyncPlayer::~AsyncPlayer() {
	// don't make the window wait for a long search to finish on its own.
	// (asked repeatedly in case the search hadn't started yet the first time)
	while (isThinking()) {
		_inner->requestStop();
		_pending.wait_for(std::chrono::milliseconds(5));
	}
}

bool AsyncPlayer::isThinking() const {
	return _pending.valid()
		&& _pending.wait_for(std::chrono::seconds(0)) != std::future_status::ready;
}

std::optional<Action> AsyncPlayer::getNextAction(const OthelloBoard& board) {
	if (!_pending.valid()) {
		// start searching on a copy of the board
		_pendingBoard = board;
		PlayerInterface* inner = _inner.get();
		_pending = std::async(std::launch::async, [inner, board]() {
			return inner->getNextAction(board);
		});
		return std::nullopt;
	}

	if (isThinking()) {
		if (_pendingBoard != board) {
			_inner->requestStop(); // position changed, its answer will be thrown away
		}
		return std::nullopt;
	}

	const auto result = _pending.get(); // leaves _pending empty for the next search
	if (_pendingBoard != board) {
		return std::nullopt; // answer is for a different position, next poll starts over
	}
	return result;
}
