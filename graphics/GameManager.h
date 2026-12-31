#pragma once

#include <memory>
#include <optional>
#include <SFML/Graphics.hpp>

#include "../othello/Game.h"
#include "../players/PlayerInterface.h"
#include "GameView.h"

// Connects the window to the game: turns input into moves, asks the current
// player for its move each frame, and draws the result. The rules live in
// Game, the move choice in the players, the drawing in GameView.
class GameManager {
public:
	GameManager(std::unique_ptr<PlayerInterface> blackPlayer, std::unique_ptr<PlayerInterface> whitePlayer);

	// runs until the window is closed
	void gameLoop();

private:
	Game _game;
	std::unique_ptr<PlayerInterface> _blackPlayer;
	std::unique_ptr<PlayerInterface> _whitePlayer;

	GameView _gameView;
	sf::RenderWindow _window;

	// which history snapshot is shown; the game only advances when viewing the latest one
	size_t _viewIdx = 0;

	// animation for the most recent AI move
	std::optional<MoveTransition> _transition;
	sf::Clock _transitionClock;
	static constexpr float kTransitionSeconds = 0.6f;

	PlayerInterface& currentPlayer();
	bool isLive() const;
	void stepHistory(int delta);

	void handleEvents();
	void handleBoardClick(int x, int y);

	// advances the game by one move if the current player is ready
	void update();
	void render();
};
