#pragma once

#include "PlayerInterface.h"
#include <atomic>
#include <chrono>

// Picks moves by searching ahead `ply` moves (minimax with alpha-beta pruning)
// and scoring the positions it reaches with evaluate().
//
// Endgame solving (optional): once there are `solveEmpties` or fewer empty
// squares left, the search goes all the way to the end of the game instead of
// stopping at `ply`. Each move fills a square, so few empties means few moves
// left and few choices per move, which makes searching to the end affordable.
// With solving on, finished games are scored by the actual result (win/loss,
// then disc margin) instead of the heuristic, wherever the search reaches them.
//
// Time budget (optional, see setTimeBudget): instead of a fixed depth, search
// 1 move ahead, then 2, then 3, ... (iterative deepening) until the time runs
// out, and play the best move from the deepest search. Fewer moves are left as
// the board fills, so the same budget automatically reaches deeper later in
// the game, and it stops early once a search has reached the end of every line.
//
// The default evaluate() sums a square-weight table over the player's own
// discs. Subclasses can override evaluate() to plug in a different heuristic
// while reusing the search (see HeuristicMinimaxPlayer).
class MinimaxPlayer : public PlayerInterface {
public:
	// solveEmpties = 0 turns endgame solving off
	MinimaxPlayer(Piece color, int ply, int solveEmpties = 0);

	std::optional<Action> getNextAction(const OthelloBoard& board) override;
	Piece getColor() const override;

	// Think for up to `budget` per move instead of searching a fixed `ply`
	// (which is then ignored). Finished games are always scored by the actual
	// result in this mode. Zero switches back to the fixed depth.
	void setTimeBudget(std::chrono::milliseconds budget);

	// asks a running search to stop as soon as possible; it then returns the
	// best move found so far. Safe to call from another thread.
	void requestStop() override;

	// fixed-depth mode: how many moves ahead the next search on `board` will look
	int searchDepth(const OthelloBoard& board) const;

	// how many moves ahead the last getNextAction managed to search completely
	int lastCompletedDepth() const;

protected:
	// score of `board` from `me`'s point of view: higher is better for `me`.
	// Called from the search, possibly on a background thread, so it must not
	// modify shared state.
	virtual float evaluate(const OthelloBoard& board, Piece me) const;

	// score of a finished game from `me`'s point of view: a win/loss term that
	// outweighs any heuristic score, plus the final disc margin
	static float finalScore(const OthelloBoard& board, Piece me);

private:
	Piece _color;
	int _ply;
	int _solveEmpties;
	std::chrono::milliseconds _budget{ 0 };
	std::atomic<bool> _stopRequested{ false };
	int _lastCompletedDepth = 0;

	// state of the search in progress (only one runs at a time)
	mutable std::chrono::steady_clock::time_point _deadline;
	mutable bool _hasDeadline = false;
	mutable bool _aborted = false;       // out of time or stopped: results are unusable
	mutable bool _hitDepthLimit = false; // some line was cut off before the game ended
	mutable unsigned _nodes = 0;

	// best move among those fully searched to `depth` (nullopt if the search
	// was aborted before finishing even one)
	std::optional<Action> searchRoot(const OthelloBoard& board, const std::vector<Action>& actions, int depth) const;
	float search(const OthelloBoard& board, Piece toMove, int depth, float alpha, float beta) const;
	float scoreLeaf(const OthelloBoard& board, bool gameOver) const;
	bool outOfTime() const;
	bool scoresFinishedGames() const;
};
