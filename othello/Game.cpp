#include "Game.h"
#include <stdexcept>

Game::Game() : Game(OthelloBoard(), Piece::Black) {}

Game::Game(const OthelloBoard& start, Piece toMove) :
	_board(start),
	_currentPlayer(toMove),
	_history{ start } {
	if (toMove != Piece::Black && toMove != Piece::White) {
		throw std::invalid_argument("toMove must be Black or White");
	}
	passIfStuck();
}

void Game::passIfStuck() {
	if (!_board.gameOver() && _board.getValidActions(_currentPlayer).empty()) {
		_currentPlayer = getOppositeColor(_currentPlayer);
	}
}

const OthelloBoard& Game::board() const {
	return _board;
}

Piece Game::currentPlayer() const {
	return _currentPlayer;
}

std::vector<Action> Game::validActions() const {
	return _board.getValidActions(_currentPlayer);
}

bool Game::isOver() const {
	return _board.gameOver();
}

void Game::play(const Action& action) {
	if (std::get<2>(action) != _currentPlayer) {
		throw std::invalid_argument("not this player's turn");
	}
	_board.performAction(action); // throws if illegal
	_history.push_back(_board);

	_currentPlayer = getOppositeColor(_currentPlayer);
	passIfStuck();
}

const std::vector<OthelloBoard>& Game::history() const {
	return _history;
}

size_t Game::moveCount() const {
	return _history.size() - 1;
}
