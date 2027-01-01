#include "GameView.h"
#include "Assets.h"
#include "SFML/Graphics/RenderTarget.hpp"
#include "SFML/Graphics/RenderWindow.hpp"
#include "SFML/Graphics/Shader.hpp"
#include "SFML/System/Vector2.hpp"
#include <SFML/Graphics/RenderTexture.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/CircleShape.hpp>
#include <filesystem>
#include <iostream>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Text.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace {
	constexpr float kPi = 3.14159265f;

	float clamp01(const float x) {
		return std::max(0.f, std::min(1.f, x));
	}

	// overshoots slightly then settles at 1, gives the placed piece a "pop"
	float easeOutBack(const float t) {
		const float c1 = 1.70158f;
		const float c3 = c1 + 1.f;
		const float u = t - 1.f;
		return 1.f + c3 * u * u * u + c1 * u * u;
	}
}


GameView::GameView() :
	_pieceBuffer(8.f),
	_pieceRadius(32.f),
	_boardSquareSize((_pieceRadius + _pieceBuffer) * 2),
	_boardSize(8 * _boardSquareSize),
	_historyBarHeight(64.f),
	_buttonSize(40.f) {
	if (!_font.loadFromFile(assetPath("RobotoMono-Regular.ttf"))) {
		printf("[Error] unable to load font from file\n");
	}
}

float GameView::getWindowHeight() const {
	return _boardSize + _historyBarHeight;
}

sf::FloatRect GameView::getPrevButtonRect() const {
	const float pad = (_historyBarHeight - _buttonSize) / 2;
	return sf::FloatRect(pad * 2, _boardSize + pad, _buttonSize, _buttonSize);
}

sf::FloatRect GameView::getNextButtonRect() const {
	const float pad = (_historyBarHeight - _buttonSize) / 2;
	return sf::FloatRect(_boardSize - pad * 2 - _buttonSize, _boardSize + pad, _buttonSize, _buttonSize);
}

float GameView::getBoardSize() const {
	return _boardSize;
}

float GameView::getBoardSquareSize() const {
	return _boardSquareSize;
}

void GameView::renderGameState(sf::RenderWindow& window, const OthelloBoard& othello, const std::vector<Action>& hints) {
	drawGameState(window, othello, hints);
}

std::vector<int> MoveTransition::flipDistances() const {
	std::vector<int> distances;
	for (int row = 0; row < 8; row++) {
		for (int col = 0; col < 8; col++) {
			const Piece b = before[row][col];
			const Piece a = after[row][col];
			if (b != a && b != Piece::Empty && a != Piece::Empty) {
				distances.push_back(std::max(std::abs(row - placedRow), std::abs(col - placedCol)));
			}
		}
	}
	std::sort(distances.begin(), distances.end());
	distances.erase(std::unique(distances.begin(), distances.end()), distances.end());
	return distances;
}

void GameView::renderTransition(sf::RenderWindow& window, const MoveTransition& transition) {
	drawGameGrid(window);

	// flips ripple outward from the newly placed piece
	const int placedRow = transition.placedRow;
	const int placedCol = transition.placedCol;

	using namespace TransitionTiming;
	const float t = transition.progress;

	for (int row = 0; row < 8; row++) {
		for (int col = 0; col < 8; col++) {
			const Piece before = transition.before[row][col];
			const Piece after = transition.after[row][col];

			if (row == placedRow && col == placedCol) {
				// new piece pops in, red marker appears once it lands
				const float p = clamp01(t / kPlaceDuration);
				if (p >= 1.f) {
					drawPiece(window, after, row, col);
					drawLastMoveMarker(window, row, col);
				}
				else {
					const float scale = std::max(0.f, easeOutBack(p));
					drawPiece(window, after, row, col, scale, scale);
				}
			}
			else if (before != after && before != Piece::Empty && after != Piece::Empty) {
				// flipped piece: squash horizontally, swap color at the midpoint, expand
				const int dist = placedRow < 0 ? 1 : std::max(std::abs(row - placedRow), std::abs(col - placedCol));
				const float f = clamp01((t - flipStartTime(dist)) / kFlipDuration);
				const float scaleX = std::abs(std::cos(kPi * f));
				const float scaleY = 1.f + 0.12f * std::sin(kPi * f);
				drawPiece(window, f < 0.5f ? before : after, row, col, scaleX, scaleY);
			}
			else {
				drawPiece(window, after, row, col);
			}
		}
	}
}

void GameView::renderHistoryBar(sf::RenderWindow& window, const OthelloBoard& displayed, size_t moveIdx, size_t moveCount, bool isLive) {
	sf::RectangleShape bar(sf::Vector2f(_boardSize, _historyBarHeight));
	bar.setPosition(0.f, _boardSize);
	bar.setFillColor(sf::Color(32, 45, 28));
	window.draw(bar);

	drawArrowButton(window, getPrevButtonRect(), true, moveIdx > 0);
	drawArrowButton(window, getNextButtonRect(), false, moveIdx < moveCount);

	const auto& [blackScore, whiteScore] = displayed.getScore();

	sf::Text moveText;
	moveText.setFont(_font);
	moveText.setCharacterSize(20);
	moveText.setFillColor(sf::Color::White);
	moveText.setString("Move " + std::to_string(moveIdx) + " / " + std::to_string(moveCount));

	sf::Text subText;
	subText.setFont(_font);
	subText.setCharacterSize(14);
	subText.setFillColor(isLive ? sf::Color(170, 190, 160) : sf::Color(240, 200, 90));
	subText.setString(
		"B " + std::to_string(blackScore) + "  W " + std::to_string(whiteScore)
		+ (isLive ? "" : "   replay (paused)")
	);

	const sf::FloatRect moveBounds = moveText.getLocalBounds();
	const sf::FloatRect subBounds = subText.getLocalBounds();
	moveText.setPosition(std::round((_boardSize - moveBounds.width) / 2 - moveBounds.left), _boardSize + 8.f);
	subText.setPosition(std::round((_boardSize - subBounds.width) / 2 - subBounds.left), _boardSize + 38.f);
	window.draw(moveText);
	window.draw(subText);
}

void GameView::drawArrowButton(sf::RenderTarget& renderTarget, const sf::FloatRect& rect, bool pointsLeft, bool enabled) {
	sf::RectangleShape button(sf::Vector2f(rect.width, rect.height));
	button.setPosition(rect.left, rect.top);
	button.setFillColor(enabled ? sf::Color(63, 90, 54) : sf::Color(45, 60, 40));
	button.setOutlineColor(enabled ? sf::Color(120, 150, 110) : sf::Color(60, 75, 55));
	button.setOutlineThickness(1.f);
	renderTarget.draw(button);

	// triangle: a 3-point circle points up by default, rotate it to point left/right
	const float radius = rect.width * 0.28f;
	sf::CircleShape arrow(radius, 3);
	arrow.setOrigin(radius, radius);
	arrow.setPosition(rect.left + rect.width / 2, rect.top + rect.height / 2);
	arrow.setRotation(pointsLeft ? -90.f : 90.f);
	arrow.setFillColor(enabled ? sf::Color::White : sf::Color(90, 105, 85));
	renderTarget.draw(arrow);
}


bool GameView::ensureBlurResources() {
	if (_blurInitialized) {
		return _blurAvailable;
	}
	_blurInitialized = true;

	if (!sf::Shader::isAvailable()) {
		std::cerr << "Shader not available\n";
		return false;
	}
	if (!_blurShader.loadFromFile(assetPath("Blur.frag"), sf::Shader::Fragment)) {
		std::cerr << "Couldn't load fragment shader\n";
		return false;
	}
	_blurShader.setUniform("blurSize", 8);
	_blurShader.setUniform("texelSize", sf::Glsl::Vec2(1.f / _boardSize, 1.f / _boardSize));
	_blurShader.setUniform("texture", sf::Shader::CurrentTexture);

	const unsigned textureSize = static_cast<unsigned>(std::lround(_boardSize));
	if (!_boardTexture.create(textureSize, textureSize) || !_blurredTexture.create(textureSize, textureSize)) {
		std::cerr << "Error creating render texture\n";
		return false;
	}

	_blurAvailable = true;
	return true;
}

void GameView::renderGameOver(sf::RenderWindow& window, const OthelloBoard& othello) {
	// draw the board blurred behind the score panel (plain board if blur isn't available)
	if (ensureBlurResources()) {
		if (!_blurredBoard || *_blurredBoard != othello) {
			// draw the board, then run it through the blur shader once
			drawGameState(_boardTexture, othello);
			_boardTexture.display();

			sf::RenderStates statesBlur;
			statesBlur.blendMode = sf::BlendMode(sf::BlendMode::One, sf::BlendMode::OneMinusSrcAlpha);
			statesBlur.shader = &_blurShader;

			_blurredTexture.clear(sf::Color::Transparent);
			_blurredTexture.draw(sf::Sprite(_boardTexture.getTexture()), statesBlur);
			_blurredTexture.display();
			_blurredBoard = othello;
		}
		window.draw(sf::Sprite(_blurredTexture.getTexture()));
	}
	else {
		drawGameState(window, othello);
	}

	// draw score count window
	const int winnerTextSize = 36;
	const int textSize = 24;

	const float menuSize = _boardSize * 0.6f;
	const float menuVerticalPadding = winnerTextSize;
	const float textPadding = textSize;

	const float menuHeight = 
		winnerTextSize + 2 * textSize	// height of text
		+ menuVerticalPadding * 2		// vertical padding
		+ textPadding * 2;				// text padding


	sf::RectangleShape menuRectangle(sf::Vector2f(menuSize, menuHeight));
	menuRectangle.setPosition(sf::Vector2f(
		_boardSize / 2 - menuSize / 2, 
		_boardSize / 2 - menuHeight / 2
	));
	menuRectangle.setFillColor(sf::Color(0, 0, 0, 204) /* 80% opacity */);
	window.draw(menuRectangle);


	const sf::Font& font = _font;

	sf::Text winnerText;
	winnerText.setFont(font); // font is a sf::Font
	winnerText.setCharacterSize(winnerTextSize); // in pixels, not points!
	winnerText.setFillColor(sf::Color::White);
	winnerText.setStyle(sf::Text::Bold);

	// draw winner text
	const auto& [blackScore, whiteScore] = othello.getScore();
	std::string winnerStr = "";
	if (blackScore == whiteScore) {
		winnerStr = "Tie!";
	}
	else if (blackScore > whiteScore) {
		winnerStr = "Black wins!";
	}
	else {
		winnerStr = "White wins!";
	}
	winnerText.setString(winnerStr);

	const  sf::FloatRect winnerTextBounds = winnerText.getLocalBounds();
	const sf::Vector2f menuRectangleSize(menuRectangle.getSize());
	winnerText.setPosition(sf::Vector2f(
		menuRectangle.getPosition().x + (menuRectangleSize.x - winnerTextBounds.width) / 2,
		menuRectangle.getPosition().y + menuVerticalPadding
	));
	window.draw(winnerText);

	// draw white piece score
	sf::Text whiteText;
	whiteText.setFont(font); // font is a sf::Font
	whiteText.setCharacterSize(textSize); // in pixels, not points!
	whiteText.setFillColor(sf::Color::White);
	//whiteText.setStyle(sf::Text::Bold);
	whiteText.setString("(white) x " + std::to_string(whiteScore));

	const  sf::FloatRect whiteTextBounds = whiteText.getLocalBounds();
	whiteText.setPosition(sf::Vector2f(
		menuRectangle.getPosition().x + (menuRectangleSize.x - whiteTextBounds.width) / 2,
		winnerText.getPosition().y + winnerTextSize + textPadding
	));
	window.draw(whiteText);

	// draw black piece score
	sf::Text blackText;
	blackText.setFont(font); // font is a sf::Font
	blackText.setCharacterSize(textSize); // in pixels, not points!
	blackText.setFillColor(sf::Color::White);
	//blackText.setStyle(sf::Text::Bold);

	blackText.setString("(black) x " + std::to_string(blackScore));
	const  sf::FloatRect blackTextBounds = whiteText.getLocalBounds();
	blackText.setPosition(sf::Vector2f(
		menuRectangle.getPosition().x + (menuRectangleSize.x - blackTextBounds.width) / 2,
		whiteText.getPosition().y + textSize + textPadding
	));
	window.draw(blackText);
}

void GameView::drawGameGrid(sf::RenderTarget& renderTarget) {
	renderTarget.clear();

	// draw board rectangle
	sf::RectangleShape boardRectangle(sf::Vector2f(_boardSize, _boardSize));
	sf::Color forestGreen = sf::Color(63, 90, 54);
	boardRectangle.setFillColor(forestGreen);
	renderTarget.draw(boardRectangle);

	for (int i = 1; i < 8; i++) {
		// draw horizontal board lines
		sf::Vertex horizontalLine[] = {
			sf::Vertex(sf::Vector2f(0.f, _boardSquareSize * i), sf::Color::Black),
			sf::Vertex(sf::Vector2f(_boardSize, _boardSquareSize * i), sf::Color::Black)
		};
		renderTarget.draw(horizontalLine, 2, sf::Lines);

		// draw vertical board lines
		sf::Vertex verticalLine[] = {
			sf::Vertex(sf::Vector2f(_boardSquareSize * i, 0.f), sf::Color::Black),
			sf::Vertex(sf::Vector2f(_boardSquareSize * i, _boardSize), sf::Color::Black)
		};
		renderTarget.draw(verticalLine, 2, sf::Lines);
	}
}

void GameView::drawPiece(
	sf::RenderTarget& renderTarget,
	const Piece& color,
	const int row,
	const int col,
	const float scaleX,
	const float scaleY
) {
	if (color == Piece::Empty) {
		return;
	}

	const float rowPos = _boardSquareSize / 2 + _boardSquareSize * row;
	const float colPos = _boardSquareSize / 2 + _boardSquareSize * col;

	// for ease of calculation, set origin to be at center of circle
	sf::CircleShape piece(_pieceRadius);
	piece.setOrigin(sf::Vector2f(_pieceRadius, _pieceRadius));
	piece.setPosition(sf::Vector2f(colPos, rowPos));
	piece.setScale(scaleX, scaleY);
	if (color == Piece::Black) {
		piece.setFillColor(sf::Color::Black);
	}
	else {
		piece.setFillColor(sf::Color::White);
		piece.setOutlineColor(sf::Color::Black);
		piece.setOutlineThickness(1);
	}
	renderTarget.draw(piece);
}

// translucent disc showing a square the current player can move to
void GameView::drawHint(sf::RenderTarget& renderTarget, const int row, const int col) {
	sf::CircleShape hint(_pieceRadius);
	hint.setOrigin(sf::Vector2f(_pieceRadius, _pieceRadius));
	hint.setPosition(sf::Vector2f(
		_boardSquareSize / 2 + _boardSquareSize * col,
		_boardSquareSize / 2 + _boardSquareSize * row
	));
	hint.setFillColor(sf::Color(0, 0, 0, 64)); // 25% opacity
	renderTarget.draw(hint);
}

// red bullseye on the most recently placed piece
void GameView::drawLastMoveMarker(sf::RenderTarget& renderTarget, const int row, const int col) {
	sf::CircleShape bullseye(4);
	bullseye.setOrigin(sf::Vector2f(4, 4));
	bullseye.setFillColor(sf::Color::Red);
	bullseye.setPosition(sf::Vector2f(
		_boardSquareSize / 2 + _boardSquareSize * col,
		_boardSquareSize / 2 + _boardSquareSize * row
	));
	renderTarget.draw(bullseye);
}

void GameView::drawGameState(sf::RenderTarget& renderTarget, const OthelloBoard& othello, const std::vector<Action>& hints) {
	drawGameGrid(renderTarget);

	Piece board[8][8];
	othello.copyBoard(board);
	for (int row = 0; row < 8; row++) {
		for (int col = 0; col < 8; col++) {
			drawPiece(renderTarget, board[row][col], row, col);
		}
	}

	if (const auto lastMove = othello.getLastMove()) {
		drawLastMoveMarker(renderTarget, lastMove->first, lastMove->second);
	}

	for (const auto& [row, col, _] : hints) {
		drawHint(renderTarget, row, col);
	}
}

void GameView::renderSkipBanner(sf::RenderWindow& window, float opacity) {
	const auto alpha = static_cast<sf::Uint8>(std::lround(255.f * std::clamp(opacity, 0.f, 1.f)));

	sf::Text skipText;
	skipText.setFont(_font);
	skipText.setString("SKIP");
	skipText.setCharacterSize(static_cast<unsigned>(std::lround(_boardSize * 0.2f)));
	skipText.setStyle(sf::Text::Bold);
	skipText.setFillColor(sf::Color(220, 30, 30, alpha));
	skipText.setOutlineColor(sf::Color(0, 0, 0, alpha)); // readable over both piece colors
	skipText.setOutlineThickness(_boardSize * 0.008f);

	// center the glyphs themselves (local bounds don't start at 0,0)
	const sf::FloatRect bounds = skipText.getLocalBounds();
	skipText.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
	skipText.setPosition(_boardSize / 2.f, _boardSize / 2.f);
	window.draw(skipText);
}
