#pragma once

#include "MinimaxPlayer.h"

// MinimaxPlayer with a richer evaluation, ported from Kartik Kukreja's
// "Heuristic Function for Reversi (Othello)":
// https://kartikkukreja.wordpress.com/2013/03/30/heuristic-function-for-reversiothello/
// https://github.com/kartikkukreja/blog-codes/blob/master/src/Heuristic%20Function%20for%20Reversi%20(Othello).cpp
//
// Combines (from `me`'s point of view, positive = good for `me`):
//   p  disc count difference
//   c  corners owned
//   l  discs next to an empty corner (penalized: they hand the corner over)
//   m  mobility, number of legal moves
//   f  frontier discs, next to an empty square (penalized: easy to flip)
//   d  square-weight table
// score = 10 p + 801.724 c + 382.026 l + 78.922 m + 74.396 f + 10 d
// The search (minimax + alpha-beta) is inherited unchanged.
class HeuristicMinimaxPlayer : public MinimaxPlayer {
public:
	using MinimaxPlayer::MinimaxPlayer;

protected:
	float evaluate(const OthelloBoard& board, Piece me) const override;
};
