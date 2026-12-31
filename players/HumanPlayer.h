#pragma once

#include "PlayerInterface.h"
#include <utility>

// A player controlled by mouse clicks: the game forwards clicks through
// onSquareClicked, and the next legal clicked square becomes the move.
class HumanPlayer : public PlayerInterface {
private:
	Piece _color;
	std::optional<std::pair<int, int>> _pendingClick;

public:
	explicit HumanPlayer(Piece color);

	std::optional<Action> getNextAction(const OthelloBoard& board) override;
	Piece getColor() const override;
	bool isHuman() const override;
	void onSquareClicked(int row, int col) override;
};
