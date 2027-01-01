#include "GameManager.h"
#include "Assets.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>

GameManager::GameManager(std::unique_ptr<PlayerInterface> blackPlayer, std::unique_ptr<PlayerInterface> whitePlayer) :
	_blackPlayer(std::move(blackPlayer)),
	_whitePlayer(std::move(whitePlayer)) {
	if (!_blackPlayer || !_whitePlayer
		|| _blackPlayer->getColor() != Piece::Black
		|| _whitePlayer->getColor() != Piece::White) {
		throw std::invalid_argument("GameManager needs a Black player and a White player");
	}

	sf::ContextSettings settings;
	settings.antialiasingLevel = 4;

	_window.create(
		sf::VideoMode(
			static_cast<unsigned>(std::lround(_gameView.getBoardSize())),
			static_cast<unsigned>(std::lround(_gameView.getWindowHeight())),
			32
		),
		"Othello",
		sf::Style::Titlebar | sf::Style::Close,
		settings
	);
	_window.setVerticalSyncEnabled(true);

	// set window icon
	sf::Image icon;
	if (icon.loadFromFile(assetPath("othello_icon.png"))) {
		const sf::Vector2u iconSize = icon.getSize();
		_window.setIcon(iconSize.x, iconSize.y, icon.getPixelsPtr());
	}
}

PlayerInterface& GameManager::currentPlayer() {
	return _game.currentPlayer() == Piece::Black ? *_blackPlayer : *_whitePlayer;
}

bool GameManager::isLive() const {
	return _viewIdx + 1 == _game.history().size();
}

void GameManager::stepHistory(int delta) {
	const long long target = (long long)_viewIdx + delta;
	const long long last = (long long)_game.history().size() - 1;
	const size_t newIdx = (size_t)std::max(0LL, std::min(last, target));
	if (newIdx != _viewIdx) {
		_viewIdx = newIdx;
		_transition.reset(); // don't resume a stale animation
		_pendingFlipSounds.clear();
		_skipShownFrom.reset();
	}
}

void GameManager::handleEvents() {
	sf::Event event;
	while (_window.pollEvent(event)) {
		switch (event.type) {
		case sf::Event::Closed:
			_window.close();
			break;

		case sf::Event::KeyPressed:
			if (event.key.code == sf::Keyboard::Left) stepHistory(-1);
			else if (event.key.code == sf::Keyboard::Right) stepHistory(1);
			else if (event.key.code == sf::Keyboard::Home) stepHistory(-(int)_game.history().size());
			else if (event.key.code == sf::Keyboard::End) stepHistory((int)_game.history().size());
			else if (event.key.code == sf::Keyboard::M) _sounds.setMuted(!_sounds.isMuted());
			break;

		case sf::Event::MouseButtonPressed: {
			if (event.mouseButton.button != sf::Mouse::Left) {
				break;
			}
			const sf::Vector2f click((float)event.mouseButton.x, (float)event.mouseButton.y);
			if (_gameView.getPrevButtonRect().contains(click)) {
				stepHistory(-1);
			}
			else if (_gameView.getNextButtonRect().contains(click)) {
				stepHistory(1);
			}
			else {
				handleBoardClick(event.mouseButton.x, event.mouseButton.y);
			}
			break;
		}

		default:
			break;
		}
	}
}

void GameManager::handleBoardClick(int x, int y) {
	const float squareSize = _gameView.getBoardSquareSize();
	const int row = static_cast<int>(std::floor(y / squareSize));
	const int col = static_cast<int>(std::floor(x / squareSize));
	if (row < 0 || row >= 8 || col < 0 || col >= 8) {
		return; // click on the history bar, not the board
	}
	if (isLive() && !_transition && !_game.isOver()) {
		currentPlayer().onSquareClicked(row, col);
	}
}

void GameManager::update() {
	// paused while replaying history or animating the last move
	if (!isLive() || _transition || _game.isOver()) {
		return;
	}

	PlayerInterface& player = currentPlayer();
	const auto action = player.getNextAction(_game.board());
	if (!action) {
		return; // player isn't ready yet
	}

	MoveTransition transition;
	_game.board().copyBoard(transition.before);

	try {
		_game.play(*action);
	}
	catch (const std::invalid_argument& e) {
		fprintf(stderr, "[Error] %s\n", e.what());
		return;
	}
	_game.board().printBoard();
	_viewIdx = _game.history().size() - 1;

	_game.board().copyBoard(transition.after);
	transition.placedRow = std::get<0>(*action);
	transition.placedCol = std::get<1>(*action);

	// animate AI moves (human moves appear instantly where they clicked)
	const bool animate = !player.isHuman();
	scheduleMoveSounds(transition, animate);
	if (animate) {
		_transition = transition;
		_transitionClock.restart();
	}

	// same player to move again: the other one had no legal move and was skipped
	const Piece mover = std::get<2>(*action);
	if (!_game.isOver() && _game.currentPlayer() == mover) {
		_skipClock.restart();
		_skipShownFrom = animate ? kTransitionSeconds : 0.f;
	}
	else {
		_skipShownFrom.reset();
	}
}

void GameManager::renderSkipBanner() {
	if (!_skipShownFrom || !isLive()) {
		return;
	}
	const float t = _skipClock.getElapsedTime().asSeconds() - *_skipShownFrom;
	if (t >= kSkipSeconds) {
		_skipShownFrom.reset();
		return;
	}
	if (t < 0.f) {
		return; // move animation still playing
	}
	// quick fade in, hold, slower fade out
	const float fadeIn = std::min(1.f, t / 0.1f);
	const float fadeOut = std::min(1.f, (kSkipSeconds - t) / 0.4f);
	_gameView.renderSkipBanner(_window, std::min(fadeIn, fadeOut));
}

void GameManager::scheduleMoveSounds(const MoveTransition& move, bool animated) {
	_sounds.playPlace();

	_pendingFlipSounds.clear();
	_moveSoundClock.restart();
	for (const int distance : move.flipDistances()) {
		// animated: tick when that ring of pieces is edge-on and swaps color.
		// not animated (human move): a quick ripple of ticks right after the clack.
		const float seconds = animated
			? TransitionTiming::flipMidpointTime(distance) * kTransitionSeconds
			: 0.06f + 0.035f * (distance - 1);
		const float pitch = 1.f + 0.05f * (distance - 1); // rises as the ripple spreads
		_pendingFlipSounds.push_back({ seconds, pitch });
	}
}

void GameManager::playDueSounds() {
	const float now = _moveSoundClock.getElapsedTime().asSeconds();
	auto it = _pendingFlipSounds.begin();
	while (it != _pendingFlipSounds.end()) {
		if (now >= it->seconds) {
			_sounds.playFlip(it->pitch);
			it = _pendingFlipSounds.erase(it);
		}
		else {
			++it;
		}
	}
}

void GameManager::render() {
	_window.clear(sf::Color::Transparent);

	if (!isLive()) {
		// replaying history: show the snapshot, game is paused
		_gameView.renderGameState(_window, _game.history()[_viewIdx]);
	}
	else if (_transition) {
		_transition->progress = _transitionClock.getElapsedTime().asSeconds() / kTransitionSeconds;
		if (_transition->progress >= 1.f) {
			_transition.reset();
			_gameView.renderGameState(_window, _game.board());
		}
		else {
			_gameView.renderTransition(_window, *_transition);
		}
	}
	else if (_game.isOver()) {
		_gameView.renderGameOver(_window, _game.board());
	}
	else {
		const std::vector<Action> hints = currentPlayer().isHuman() ? _game.validActions() : std::vector<Action>{};
		_gameView.renderGameState(_window, _game.board(), hints);
	}

	renderSkipBanner();
	_gameView.renderHistoryBar(_window, _game.history()[_viewIdx], _viewIdx, _game.moveCount(), isLive());
	_window.display();
}

void GameManager::gameLoop() {
	while (_window.isOpen()) {
		handleEvents();
		update();
		playDueSounds();
		render();
	}
}
