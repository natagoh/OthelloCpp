#include "HeuristicMinimaxPlayer.h"

namespace {
	// square weights from the reference implementation
	constexpr int kSquareWeights[8][8] = {
		{20, -3, 11,  8,  8, 11, -3, 20},
		{-3, -7, -4,  1,  1, -4, -7, -3},
		{11, -4,  2,  2,  2,  2, -4, 11},
		{ 8,  1,  2, -3, -3,  2,  1,  8},
		{ 8,  1,  2, -3, -3,  2,  1,  8},
		{11, -4,  2,  2,  2,  2, -4, 11},
		{-3, -7, -4,  1,  1, -4, -7, -3},
		{20, -3, 11,  8,  8, 11, -3, 20},
	};

	constexpr int kDirections[8][2] = {
		{-1, 0}, {-1, 1}, {0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1},
	};

	// each corner and its three neighbors
	constexpr int kCorners[4][2] = { {0, 0}, {0, 7}, {7, 0}, {7, 7} };
	constexpr int kCornerNeighbors[4][3][2] = {
		{ {0, 1}, {1, 1}, {1, 0} },
		{ {0, 6}, {1, 6}, {1, 7} },
		{ {7, 1}, {6, 1}, {6, 0} },
		{ {6, 7}, {6, 6}, {7, 6} },
	};

	bool inRange(int r, int c) {
		return r >= 0 && r < 8 && c >= 0 && c < 8;
	}

	// the reference's normalization: +100 * mine / total when ahead,
	// -100 * theirs / total when behind, 0 when equal
	float share(int mine, int theirs) {
		if (mine > theirs) return 100.f * mine / (mine + theirs);
		if (mine < theirs) return -100.f * theirs / (mine + theirs);
		return 0.f;
	}

	int countMoves(const OthelloBoard& board, Piece player) {
		int count = 0;
		for (int r = 0; r < 8; r++) {
			for (int c = 0; c < 8; c++) {
				if (board.isValidAction(std::make_tuple(r, c, player))) {
					count++;
				}
			}
		}
		return count;
	}
}

float HeuristicMinimaxPlayer::evaluate(const OthelloBoard& board, Piece me) const {
	const Piece opp = getOppositeColor(me);
	Piece cells[8][8];
	board.copyBoard(cells);

	// disc count (p), square weights (d), frontier discs (f)
	int myDiscs = 0, oppDiscs = 0, myFrontier = 0, oppFrontier = 0;
	float d = 0.f;
	for (int r = 0; r < 8; r++) {
		for (int c = 0; c < 8; c++) {
			const Piece cell = cells[r][c];
			if (cell == Piece::Empty) {
				continue;
			}
			if (cell == me) {
				d += kSquareWeights[r][c];
				myDiscs++;
			}
			else {
				d -= kSquareWeights[r][c];
				oppDiscs++;
			}

			// frontier: next to at least one empty square
			for (const auto& dir : kDirections) {
				const int nr = r + dir[0], nc = c + dir[1];
				if (inRange(nr, nc) && cells[nr][nc] == Piece::Empty) {
					(cell == me ? myFrontier : oppFrontier)++;
					break;
				}
			}
		}
	}
	const float p = share(myDiscs, oppDiscs);
	const float f = -share(myFrontier, oppFrontier); // fewer frontier discs is better

	// corners owned (c), and discs next to a still-empty corner (l)
	int myCorners = 0, oppCorners = 0, myNearCorner = 0, oppNearCorner = 0;
	for (int i = 0; i < 4; i++) {
		const Piece corner = cells[kCorners[i][0]][kCorners[i][1]];
		if (corner == me) myCorners++;
		else if (corner == opp) oppCorners++;
		else {
			for (const auto& sq : kCornerNeighbors[i]) {
				const Piece cell = cells[sq[0]][sq[1]];
				if (cell == me) myNearCorner++;
				else if (cell == opp) oppNearCorner++;
			}
		}
	}
	const float c = 25.f * (myCorners - oppCorners);
	const float l = -12.5f * (myNearCorner - oppNearCorner);

	// mobility (m)
	const float m = share(countMoves(board, me), countMoves(board, opp));

	return 10.f * p + 801.724f * c + 382.026f * l + 78.922f * m + 74.396f * f + 10.f * d;
}
