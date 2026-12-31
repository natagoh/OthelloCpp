#pragma once
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include "../othello/OthelloBoard.h"
#include "SFML/Graphics/RenderTarget.hpp"
#include "SFML/Graphics/RenderTexture.hpp"

// board states before and after a move, plus how far along the animation is (0..1)
struct MoveTransition {
	Piece before[8][8];
	Piece after[8][8];
	float progress = 0.f;
};

class GameView {
private:
	const float _pieceBuffer;
	const float _pieceRadius;
	const float _boardSquareSize;
	const float _boardSize;
	const float _historyBarHeight;
	const float _buttonSize;
	sf::Font _font;

	void drawGameGrid(sf::RenderTarget &renderTarget);
	void drawPiece(
		sf::RenderTarget &renderTarget,
		const Piece &color,
		const int row,
		const int col,
		const float scaleX = 1.f,
		const float scaleY = 1.f
	);
	void drawBoard(sf::RenderTarget &renderTarget, const Piece board[][8]);
	void drawGameState(sf::RenderTarget &renderTarget, OthelloBoard& othello);
	void drawArrowButton(sf::RenderTarget &renderTarget, const sf::FloatRect &rect, bool pointsLeft, bool enabled);

public:
	GameView();

	// draws the current game state to the window (does not call display)
	void renderGameState(sf::RenderWindow& window, OthelloBoard& othello);

	// draws a move animation to the window (does not call display)
	void renderTransition(sf::RenderWindow& window, const MoveTransition& transition);

	// draws the game over screen (does not call display)
	void renderGameOver(sf::RenderWindow& window, OthelloBoard& othello);

	// draws the history bar under the board (does not call display)
	// moveIdx: index of the displayed snapshot (0 = start position), moveCount: number of moves played
	void renderHistoryBar(sf::RenderWindow& window, OthelloBoard& displayed, size_t moveIdx, size_t moveCount, bool isLive);

	const sf::FloatRect getPrevButtonRect();
	const sf::FloatRect getNextButtonRect();

	const float getBoardSquareSize();
	const float getBoardSize();
	const float getWindowHeight();
};
