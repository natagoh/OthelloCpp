#pragma once
#include <vector>
#include "OthelloBoard.h"

// Game rules on top of the board: whose turn it is, passing, and move history.
// No graphics code, so it can be unit tested on its own.
class Game {
private:
	OthelloBoard _board;
	Piece _currentPlayer;
	std::vector<OthelloBoard> _history; // _history[0] is the start position

	// if the current player has no legal move (and the game isn't over), the turn passes
	void passIfStuck();

public:
	// standard starting position, Black to move
	Game();

	// custom position, `toMove` to move (passes immediately if they have no move)
	explicit Game(const OthelloBoard& start, Piece toMove = Piece::Black);

	const OthelloBoard& board() const;
	Piece currentPlayer() const;
	std::vector<Action> validActions() const;
	bool isOver() const;

	// plays a move for the current player, then hands the turn over (skipping a
	// player who has no legal move). Throws std::invalid_argument if the move is
	// illegal or not the current player's.
	void play(const Action& action);

	// board after each move; history()[0] is the start position
	const std::vector<OthelloBoard>& history() const;

	// number of moves played so far
	size_t moveCount() const;
};
