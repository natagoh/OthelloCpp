#pragma once
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <optional>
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

	// distance (in king moves) from the placed piece to each flipped piece,
	// sorted and without duplicates: one entry per "ring" of the flip ripple
	std::vector<int> flipDistances() const;
};

// Timing of a move animation, as fractions of the whole transition (0..1).
// Shared by the drawing code and the sound schedule so they stay in sync.
namespace TransitionTiming {
	constexpr float kPlaceDuration = 0.35f; // placed piece pops in
	constexpr float kFlipStart = 0.25f;     // first ring of flips starts
	constexpr float kFlipStagger = 0.06f;   // delay per ring further out
	constexpr float kFlipDuration = 0.3f;   // length of one flip

	// when a flip `distance` rings out starts
	constexpr float flipStartTime(int distance) {
		return kFlipStart + kFlipStagger * (distance - 1);
	}

	// when that flip is edge-on and swaps color (where its sound plays)
	constexpr float flipMidpointTime(int distance) {
		return flipStartTime(distance) + kFlipDuration * 0.5f;
	}
}

class GameView {
private:
	const float _pieceBuffer;
	const float _pieceRadius;
	const float _boardSquareSize;
	const float _boardSize;
	const float _historyBarHeight;
	const float _buttonSize;
	sf::Font _font;

	// game-over blur: resources are created on first use. The final board doesn't
	// change, so it is blurred once into _blurredTexture and reused every frame.
	sf::Shader _blurShader;
	sf::RenderTexture _boardTexture;
	sf::RenderTexture _blurredTexture;
	std::optional<OthelloBoard> _blurredBoard; // board currently in _blurredTexture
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

	// draws a big red "SKIP" centered on the board, for when a player has no
	// legal move and loses their turn. opacity: 0 (invisible) to 1
	void renderSkipBanner(sf::RenderWindow& window, float opacity);

	// draws the history bar under the board (does not call display)
	// moveIdx: index of the displayed snapshot (0 = start position), moveCount: number of moves played
	void renderHistoryBar(sf::RenderWindow& window, const OthelloBoard& displayed, size_t moveIdx, size_t moveCount, bool isLive);

	sf::FloatRect getPrevButtonRect() const;
	sf::FloatRect getNextButtonRect() const;

	float getBoardSquareSize() const;
	float getBoardSize() const;
	float getWindowHeight() const;
};
