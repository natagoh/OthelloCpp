#pragma once
#include <optional>
#include <utility>
#include <vector>
#include <tuple>

// contents of a board square: game state only
// (UI concerns like move hints and the last-move marker live outside the board)
enum class Piece {
	Empty = '-',
	White = 'O',
	Black = 'X',
};

// an action consists of coordinates and the piece which will be placed there
typedef std::tuple<int, int, Piece> Action;

// returns the other player's color (Empty stays Empty)
Piece getOppositeColor(Piece color);

class OthelloBoard
{

private:
	Piece _board[8][8];

	// (row, col) of the most recently placed piece, if any
	std::optional<std::pair<int, int>> _lastMove;

public:
	OthelloBoard();

	// clears the board to the starting position
	void clearBoard();

	// prints the board state (most recent move is shown in lowercase)
	void printBoard() const;

	// sets the board to a given configuration, clears the last move
	void setBoard(const Piece val[][8]);

	// copies the board into a destination array
	void copyBoard(Piece dest[][8]) const;

	// gets all of the valid actions for the given player, each square at most once
	std::vector<Action> getValidActions(Piece player) const;

	// true if placing the action's piece at its square captures at least one piece
	bool isValidAction(const Action &action) const;

	// places the piece and flips captured pieces
	// throws std::invalid_argument if the action is not a legal move
	void performAction(const Action &action);

	// (row, col) of the most recently placed piece, if any
	std::optional<std::pair<int, int>> getLastMove() const;

	// checks if the game is over (no more possible actions for either player)
	bool gameOver() const;

	// returns tuple of (black, white) scores
	std::tuple<int, int> getScore() const;

	// compares square contents only (ignores the last-move marker)
	bool operator==(const OthelloBoard &other) const;
	bool operator!=(const OthelloBoard &other) const { return !(*this == other); }

};
