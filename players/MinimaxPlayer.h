#pragma once

#include "PlayerInterface.h"
#include <vector>

// Picks moves by searching ahead `ply` moves and scoring positions with a
// square-weight table.
class MinimaxPlayer : public PlayerInterface {

private:
	Piece _color;
	int _ply;

public:
	MinimaxPlayer(Piece color, int ply);

	std::optional<Action> getNextAction(const OthelloBoard& board) override;
	Piece getColor() const override;
};
