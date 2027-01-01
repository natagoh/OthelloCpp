#pragma once

#include <memory>
#include <optional>
#include <vector>
#include <SFML/Graphics.hpp>

#include "../othello/Game.h"
#include "../players/PlayerInterface.h"
#include "GameView.h"
#include "SoundEffects.h"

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

	// flip sounds waiting to play, timed from the start of the move
	struct ScheduledFlipSound {
		float seconds;
		float pitch;
	};
	SoundEffects _sounds;
	std::vector<ScheduledFlipSound> _pendingFlipSounds;
	sf::Clock _moveSoundClock;

	// "SKIP" banner, shown when a move leaves the other player without a legal
	// move (after the move's animation). Seconds on _skipClock when it appears.
	std::optional<float> _skipShownFrom;
	sf::Clock _skipClock;
	static constexpr float kSkipSeconds = 1.5f;
	void renderSkipBanner();

	// plays the placement sound now and schedules one flip sound per ring of
	// flipped pieces (in time with the animation when `animated`)
	void scheduleMoveSounds(const MoveTransition& move, bool animated);
	void playDueSounds();

	PlayerInterface& currentPlayer();
	bool isLive() const;
	void stepHistory(int delta);

	void handleEvents();
	void handleBoardClick(int x, int y);

	// advances the game by one move if the current player is ready
	void update();
	void render();
};
