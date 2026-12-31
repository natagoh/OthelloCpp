#include "OthelloBoard.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

namespace {
	bool inRange(int i, int j) {
		return i >= 0 && j >= 0 && i < 8 && j < 8;
	}

	const int kDirections[8][2] = {
		{-1, -1}, {-1, 0}, {-1, 1},
		{ 0, -1},          { 0, 1},
		{ 1, -1}, { 1, 0}, { 1, 1},
	};
}

Piece getOppositeColor(Piece color) {
	switch (color) {
	case Piece::White: return Piece::Black;
	case Piece::Black: return Piece::White;
	default: return Piece::Empty;
	}
}

OthelloBoard::OthelloBoard() {
	this->clearBoard();
}

void OthelloBoard::clearBoard() {
	for (auto& arr : _board)
		std::fill(std::begin(arr), std::end(arr), Piece::Empty);
	_board[3][3] = Piece::White;
	_board[3][4] = Piece::Black;
	_board[4][3] = Piece::Black;
	_board[4][4] = Piece::White;
	_lastMove.reset();
}

void OthelloBoard::printBoard() const {
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			char c = (char)_board[i][j];
			if (_lastMove && _lastMove->first == i && _lastMove->second == j) {
				c = (char)std::tolower(c);
			}
			printf("%c ", c);
		}
		printf("\n");
	}
	printf("\n");
}

void OthelloBoard::setBoard(const Piece val[][8]) {
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			_board[i][j] = val[i][j];
		}
	}
	_lastMove.reset();
}

void OthelloBoard::copyBoard(Piece dest[][8]) const {
	std::memcpy(dest, _board, 8 * 8 * sizeof(Piece));
}

std::vector<Action> OthelloBoard::getValidActions(Piece player) const {
	// an empty square is a valid move if, in some direction, it is followed by
	// one or more opponent pieces and then one of the player's pieces
	std::vector<Action> actions;
	for (int row = 0; row < 8; row++) {
		for (int col = 0; col < 8; col++) {
			const Action action = std::make_tuple(row, col, player);
			if (isValidAction(action)) {
				actions.push_back(action);
			}
		}
	}
	return actions;
}

bool OthelloBoard::isValidAction(const Action& action) const {
	const auto [row, col, pieceColor] = action;
	const Piece opponent = getOppositeColor(pieceColor);
	if (!inRange(row, col) || _board[row][col] != Piece::Empty || opponent == Piece::Empty) {
		return false;
	}

	for (const auto& dir : kDirections) {
		int r = row + dir[0];
		int c = col + dir[1];
		bool sawOpponent = false;
		while (inRange(r, c) && _board[r][c] == opponent) {
			r += dir[0];
			c += dir[1];
			sawOpponent = true;
		}
		if (sawOpponent && inRange(r, c) && _board[r][c] == pieceColor) {
			return true;
		}
	}
	return false;
}

void OthelloBoard::performAction(const Action& action) {
	const auto [row, col, pieceColor] = action;
	const Piece oppositeColor = getOppositeColor(pieceColor);

	if (!isValidAction(action)) {
		throw std::invalid_argument(
			"illegal move: (" + std::to_string(row) + ", " + std::to_string(col) + ") for " + (char)pieceColor
		);
	}

	// search all eight directions for opposite color pieces to flip
	for (const auto& dir : kDirections) {
		int r = row + dir[0];
		int c = col + dir[1];
		while (inRange(r, c) && _board[r][c] == oppositeColor) {
			r += dir[0];
			c += dir[1];
		}

		// found matching end piece, so flip everything in between
		if (inRange(r, c) && _board[r][c] == pieceColor) {
			r -= dir[0];
			c -= dir[1];
			while (r != row || c != col) {
				_board[r][c] = pieceColor;
				r -= dir[0];
				c -= dir[1];
			}
		}
	}

	// place the piece at (row, col) on the board
	_board[row][col] = pieceColor;
	_lastMove = std::make_pair(row, col);
}

std::optional<std::pair<int, int>> OthelloBoard::getLastMove() const {
	return _lastMove;
}

bool OthelloBoard::gameOver() const {
	// the game is over when neither player can move (this includes a full board)
	return getValidActions(Piece::Black).empty() && getValidActions(Piece::White).empty();
}

bool OthelloBoard::operator==(const OthelloBoard& other) const {
	return std::memcmp(_board, other._board, sizeof(_board)) == 0;
}

std::tuple<int, int> OthelloBoard::getScore() const {
	int blackCount = 0;
	int whiteCount = 0;
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			if (_board[i][j] == Piece::Black) blackCount++;
			else if (_board[i][j] == Piece::White) whiteCount++;
		}
	}

	return std::make_tuple(blackCount, whiteCount);
}
