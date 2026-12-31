#pragma once

#include <optional>
#include "../othello/OthelloBoard.h"

// A player in the game. The game loop calls getNextAction() once per frame
// while it is this player's turn, so a player can take as many frames as it
// needs (waiting for a click, thinking on a background thread, ...).
class PlayerInterface {
public:
	virtual ~PlayerInterface() = default;

	// returns the move to play, or nullopt if the player isn't ready yet
	virtual std::optional<Action> getNextAction(const OthelloBoard& board) = 0;

	virtual Piece getColor() const = 0;

	// human players get move hints and their moves aren't animated
	virtual bool isHuman() const { return false; }

	// called when the board square (row, col) is clicked during this player's turn
	virtual void onSquareClicked(int /*row*/, int /*col*/) {}

	// asks a getNextAction running on another thread to return as soon as it
	// can (with its best answer so far). Players that answer instantly ignore it.
	virtual void requestStop() {}
};
