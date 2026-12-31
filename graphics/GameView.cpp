#include "GameView.h"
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

	// strips "new piece" / hint markers so we can compare colors
	Piece baseColor(const Piece p) {
		switch (p) {
		case Piece::NewBlack: return Piece::Black;
		case Piece::NewWhite: return Piece::White;
		case Piece::Possible: return Piece::Empty;
		default: return p;
		}
	}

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
	if (!_font.loadFromFile("shaders/RobotoMono-Regular.ttf")) {
		printf("[Error] unable to load font from file\n");
	}
}

const float GameView::getWindowHeight() {
	return _boardSize + _historyBarHeight;
}

const sf::FloatRect GameView::getPrevButtonRect() {
	const float pad = (_historyBarHeight - _buttonSize) / 2;
	return sf::FloatRect(pad * 2, _boardSize + pad, _buttonSize, _buttonSize);
}

const sf::FloatRect GameView::getNextButtonRect() {
	const float pad = (_historyBarHeight - _buttonSize) / 2;
	return sf::FloatRect(_boardSize - pad * 2 - _buttonSize, _boardSize + pad, _buttonSize, _buttonSize);
}

const float GameView::getBoardSize() {
	return _boardSize;
}

const float GameView::getBoardSquareSize() {
	return _boardSquareSize;
}

void GameView::renderGameState(sf::RenderWindow& window, OthelloBoard& othello) {
	drawGameState(window, othello);
}

void GameView::renderTransition(sf::RenderWindow& window, const MoveTransition& transition) {
	drawGameGrid(window);

	// find the newly placed piece, flips ripple outward from it
	int placedRow = -1, placedCol = -1;
	for (int row = 0; row < 8; row++) {
		for (int col = 0; col < 8; col++) {
			if (baseColor(transition.before[row][col]) == Piece::Empty
				&& baseColor(transition.after[row][col]) != Piece::Empty) {
				placedRow = row;
				placedCol = col;
			}
		}
	}

	const float t = transition.progress;
	const float placeDuration = 0.35f;
	const float flipStart = 0.25f;
	const float flipStagger = 0.06f;
	const float flipDuration = 0.3f;

	for (int row = 0; row < 8; row++) {
		for (int col = 0; col < 8; col++) {
			const Piece before = baseColor(transition.before[row][col]);
			const Piece after = baseColor(transition.after[row][col]);

			if (row == placedRow && col == placedCol) {
				// new piece pops in, red marker appears once it lands
				const float p = clamp01(t / placeDuration);
				if (p >= 1.f) {
					drawPiece(window, transition.after[row][col], row, col);
				}
				else {
					const float scale = std::max(0.f, easeOutBack(p));
					drawPiece(window, after, row, col, scale, scale);
				}
			}
			else if (before != after && before != Piece::Empty && after != Piece::Empty) {
				// flipped piece: squash horizontally, swap color at the midpoint, expand
				const int dist = placedRow < 0 ? 1 : std::max(std::abs(row - placedRow), std::abs(col - placedCol));
				const float f = clamp01((t - flipStart - flipStagger * (dist - 1)) / flipDuration);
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

void GameView::renderHistoryBar(sf::RenderWindow& window, OthelloBoard& displayed, size_t moveIdx, size_t moveCount, bool isLive) {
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


void GameView::renderGameOver(sf::RenderWindow& window, OthelloBoard& othello) {
	// std::cout << std::filesystem::current_path() << std::endl;

	// initialize shader
	sf::Shader shader = sf::Shader{};
	if (!sf::Shader::isAvailable()) {
		std::cerr << "Shader not available\n";
		return;
	}
	/*
   if (!shader.loadFromFile("shaders/GaussianBlur.frag", sf::Shader::Fragment)) {
	   std::cerr << "Couldn't load fragment shader\n";
	   return;
   }
   shader.setUniform("blurOffset", sf::Glsl::Vec2{ sf::Vector2f(5.f, 10.f) });
   shader.setUniform("texture", sf::Shader::CurrentTexture);
   */

   //
	if (!shader.loadFromFile("shaders/Blur.frag", sf::Shader::Fragment)) {
		std::cerr << "Couldn't load fragment shader\n";
		return;
	}
	shader.setUniform("blurSize", 1);
	shader.setUniform("texture", sf::Shader::CurrentTexture);

	// shader settings
	sf::BlendMode blendPremultiplied = sf::BlendMode(sf::BlendMode::One, sf::BlendMode::OneMinusSrcAlpha);

	sf::RenderStates statesBlur;
	statesBlur.blendMode = blendPremultiplied;
	statesBlur.shader = &shader;

	sf::RenderStates statesPremultiplied;
	statesPremultiplied.blendMode = blendPremultiplied;


	// draw game state to render texture
	sf::RenderTexture renderTexture;
	if (!renderTexture.create(
		static_cast<unsigned>(std::lround(_boardSize)),
		static_cast<unsigned>(std::lround(_boardSize))
	)) {
		printf("Error creating render texture\n");
	}
	drawGameState(renderTexture, othello);

	// draw render texture to window
	renderTexture.display();
	const sf::Texture& windowTexture = renderTexture.getTexture();
	sf::Sprite windowSprite(windowTexture);
	window.draw(windowSprite, statesBlur);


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
	const float rowPos = _boardSquareSize / 2 + _boardSquareSize * row;
	const float colPos = _boardSquareSize / 2 + _boardSquareSize * col;

	// for ease of calculation, set origin to be at center of circle
	// black piece
	sf::CircleShape blackPiece(_pieceRadius);
	blackPiece.setOrigin(sf::Vector2f(_pieceRadius, _pieceRadius));
	blackPiece.setPosition(sf::Vector2f(colPos, rowPos));
	blackPiece.setScale(scaleX, scaleY);
	blackPiece.setFillColor(sf::Color::Black);

	// white piece
	sf::CircleShape whitePiece(_pieceRadius);
	whitePiece.setOrigin(sf::Vector2f(_pieceRadius, _pieceRadius));
	whitePiece.setPosition(sf::Vector2f(colPos, rowPos));
	whitePiece.setScale(scaleX, scaleY);
	whitePiece.setFillColor(sf::Color::White);
	whitePiece.setOutlineColor(sf::Color::Black);
	whitePiece.setOutlineThickness(1);

	// gray piece for possible moves
	sf::CircleShape possiblePiece(_pieceRadius);
	possiblePiece.setOrigin(sf::Vector2f(_pieceRadius, _pieceRadius));
	possiblePiece.setPosition(sf::Vector2f(colPos, rowPos));
	possiblePiece.setScale(scaleX, scaleY);
	possiblePiece.setFillColor(sf::Color(0, 0, 0, 64) /* 25% opacity */);

	// bullseye for new pieces
	sf::CircleShape bullseye(4);
	bullseye.setOrigin(sf::Vector2f(4, 4));
	bullseye.setFillColor(sf::Color::Red);
	bullseye.setPosition(sf::Vector2f(colPos, rowPos));

	switch (color) {
	case Piece::Black:
		renderTarget.draw(blackPiece);
		break;

	case Piece::White:
		renderTarget.draw(whitePiece);
		break;

	case Piece::NewBlack:
		renderTarget.draw(blackPiece);

		// draw a red bullseye in the center
		renderTarget.draw(bullseye);
		break;

	case Piece::NewWhite:
		renderTarget.draw(whitePiece);

		// draw a red bullseye in the center
		renderTarget.draw(bullseye);
		break;

	case Piece::Possible:
		renderTarget.draw(possiblePiece);
		break;

	case Piece::Empty:
	default:
		break;

	}
}

void GameView::drawBoard(sf::RenderTarget& renderTarget, const Piece board[][8]) {
	// render the game grid
	drawGameGrid(renderTarget);

	// render the pieces
	for (int row = 0; row < 8; row++) {
		for (int col = 0; col < 8; col++) {
			drawPiece(renderTarget, board[row][col], row, col);
		}
	}
}

void GameView::drawGameState(sf::RenderTarget& renderTarget, OthelloBoard& othello) {
	Piece board[8][8];
	othello.copyBoard(board);
	drawBoard(renderTarget, board);
}
