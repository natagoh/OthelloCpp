#pragma once
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <vector>
#include <vector>
#include "../othello/OthelloBoard.h"
#include "SFML/Graphics/RenderTarget.hpp"
#include "SFML/Graphics/RenderTexture.hpp"
#include <SFML/Graphics/Shader.hpp>

// board states before and after a move, plus how far along the animation is (0..1)
struct MoveTransition {
	Piece before[8][8];
	Piece after[8][8];
	int placedRow = -1;
	int placedCol = -1;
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

	// game-over blur: loaded on first use, then reused every frame
	sf::Shader _blurShader;
	sf::RenderTexture _boardTexture;
	bool _blurInitialized = false;
	bool _blurAvailable = false;
	bool ensureBlurResources();

	void drawGameGrid(sf::RenderTarget &renderTarget);
	void drawPiece(
		sf::RenderTarget &renderTarget,
		const Piece &color,
		const int row,
		const int col,
		const float scaleX = 1.f,
		const float scaleY = 1.f
	);
	void drawHint(sf::RenderTarget &renderTarget, const int row, const int col);
	void drawLastMoveMarker(sf::RenderTarget &renderTarget, const int row, const int col);
	void drawGameState(
		sf::RenderTarget &renderTarget,
		const OthelloBoard& othello,
		const std::vector<Action>& hints = {}
	);
	void drawArrowButton(sf::RenderTarget &renderTarget, const sf::FloatRect &rect, bool pointsLeft, bool enabled);

public:
	GameView();

	// draws the board, last-move marker and optional move hints (does not call display)
	void renderGameState(
		sf::RenderWindow& window,
		const OthelloBoard& othello,
		const std::vector<Action>& hints = {}
	);

	// draws a move animation to the window (does not call display)
	void renderTransition(sf::RenderWindow& window, const MoveTransition& transition);

	// draws the game over screen (does not call display)
	void renderGameOver(sf::RenderWindow& window, const OthelloBoard& othello);

	// draws the history bar under the board (does not call display)
	// moveIdx: index of the displayed snapshot (0 = start position), moveCount: number of moves played
	void renderHistoryBar(sf::RenderWindow& window, const OthelloBoard& displayed, size_t moveIdx, size_t moveCount, bool isLive);

	sf::FloatRect getPrevButtonRect() const;
	sf::FloatRect getNextButtonRect() const;

	float getBoardSquareSize() const;
	float getBoardSize() const;
	float getWindowHeight() const;
};
