#pragma once

#include "PlayerInterface.h"
#include <random>

// Plays a uniformly random legal move. Pass a seed for reproducible games
// (e.g. in tests); by default it is seeded from std::random_device.
class RandomPlayer : public PlayerInterface {
private:
	Piece _color;
	std::mt19937 _rng;

public:
	explicit RandomPlayer(Piece color);
	RandomPlayer(Piece color, std::mt19937::result_type seed);

	std::optional<Action> getNextAction(const OthelloBoard& board) override;
	Piece getColor() const override;
};
