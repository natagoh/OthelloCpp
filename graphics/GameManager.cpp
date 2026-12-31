#include "GameManager.h"
#include <SFML/Window/Mouse.hpp>
#include "../players/RandomPlayer.h"
#include "../players/MinimaxPlayer.h"
#include <algorithm>
#include <cmath>

GameManager::GameManager(OthelloBoard& othello) :
	_useOpponentDelay(true),
	_othello(othello),
	_gameView(GameView()),
	_viewIdx(0) {
	const float boardSize = _gameView.getBoardSize();
	sf::ContextSettings settings;
	settings.antialiasingLevel = 4;

	_window.create(
		sf::VideoMode(
			static_cast<unsigned>(std::lround(boardSize)),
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
	icon.loadFromFile("shaders/othello_icon.png");
	const sf::Vector2u iconSize = icon.getSize();
	_window.setIcon(iconSize.x, iconSize.y, icon.getPixelsPtr());

	_history.push_back(_othello);
}

bool GameManager::isLive() const {
	return _viewIdx + 1 == _history.size();
}

void GameManager::recordMove() {
	const bool wasLive = isLive();
	_history.push_back(_othello);
	if (wasLive) {
		_viewIdx = _history.size() - 1;
	}
}

void GameManager::stepHistory(int delta) {
	const long long target = (long long)_viewIdx + delta;
	const long long last = (long long)_history.size() - 1;
	const size_t newIdx = (size_t)std::max(0LL, std::min(last, target));
	if (newIdx != _viewIdx) {
		_viewIdx = newIdx;
		_transition.reset(); // don't resume a stale animation
	}
}

const std::optional<sf::Vector2i> GameManager::getMouseClickPos() {
	if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
		sf::Vector2i position = sf::Mouse::getPosition(_window);
		const float boardSquareSize = _gameView.getBoardSquareSize();
		const int row = static_cast<int>(std::floor(position.y / boardSquareSize));
		const int col = static_cast<int>(std::floor(position.x / boardSquareSize));
		printf("mouse board pos row: %i, col: %i\n", row, col);
		return position;
	}
	return std::nullopt;
}

const std::optional<Action> GameManager::getHumanAction(
	std::vector<Action> actions,
	std::optional<sf::Vector2i> mousePos
) {
	if (!mousePos.has_value()) {
		return std::nullopt;
	}

	sf::Vector2i position = sf::Mouse::getPosition(_window);
	const float boardSquareSize = _gameView.getBoardSquareSize();
	const int row = static_cast<int>(std::floor(mousePos.value().y / boardSquareSize));
	const int col = static_cast<int>(std::floor(mousePos.value().x / boardSquareSize));

	for (const auto& action : actions) {
		const auto& [i, j, _] = action;
		if (row == i && col == j) {
			return action;
		}
	}

	return std::nullopt;
}

GameStepOutcome GameManager::gameStep(
	std::shared_ptr<PlayerInterface> player,
	bool isHuman,
	const std::optional<sf::Vector2i>& mousePos
) {
	Action action;
	if (isHuman) {
		auto actions = _othello.getValidActions(player->getColor());
		if (actions.empty()) {
			// no valid actions, skip turn
			return GameStepOutcome::Action;
		}

		// show the action hints (drawn by the view, the board itself is untouched)
		_hints = actions;

		const auto humanAction = getHumanAction(actions, mousePos);
		if (!humanAction.has_value()) {
			return GameStepOutcome::Pending;
		}
		action = humanAction.value();
	}
	else {
		// add artificial delay for AI agent action
		if (_useOpponentDelay && _clock.getElapsedTime().asSeconds() <= 1) {
			return GameStepOutcome::Pending;
		}
		_clock.restart();

		auto playerAction = player->getNextAction(_othello);
		if (!playerAction.has_value()) {
			// no valid actions, skip turn
			return GameStepOutcome::Action;
		}
		action = playerAction.value();
	}

	MoveTransition transition;
	_othello.copyBoard(transition.before);

	printf("performing action\n");
	_othello.performAction(action);
	_othello.printBoard();
	_hints.clear();
	recordMove();

	// animate AI moves (human moves appear instantly where they clicked)
	if (!isHuman) {
		_othello.copyBoard(transition.after);
		transition.placedRow = std::get<0>(action);
		transition.placedCol = std::get<1>(action);
		_transition = transition;
		_transitionClock.restart();
	}

	return GameStepOutcome::Action;
}

void GameManager::pollWindowEvent() {
	bool isMouseDragging = false;
	int lastDownX, lastDownY;

	// check all the window's events that were triggered since the last iteration of the loop
	sf::Event event;
	while (_window.pollEvent(event))
	{
		switch (event.type) {
			// "close requested" event: we close the window
		case sf::Event::Closed:
			_window.close();
			break;

		case sf::Event::MouseMoved:
			if (isMouseDragging) {
				_window.setPosition(
					_window.getPosition()
					+ sf::Vector2<int>(event.mouseMove.x - lastDownX, event.mouseMove.y - lastDownY)
				);
			}
			break;
		case sf::Event::KeyPressed:
			if (event.key.code == sf::Keyboard::Left) stepHistory(-1);
			else if (event.key.code == sf::Keyboard::Right) stepHistory(1);
			else if (event.key.code == sf::Keyboard::Home) stepHistory(-(int)_history.size());
			else if (event.key.code == sf::Keyboard::End) stepHistory((int)_history.size());
			break;

		case sf::Event::MouseButtonPressed:
			if (event.mouseButton.button == sf::Mouse::Left) {
				const sf::Vector2f click((float)event.mouseButton.x, (float)event.mouseButton.y);
				if (_gameView.getPrevButtonRect().contains(click)) {
					stepHistory(-1);
					break;
				}
				if (_gameView.getNextButtonRect().contains(click)) {
					stepHistory(1);
					break;
				}
			}
			lastDownX = event.mouseButton.x;
			lastDownY = event.mouseButton.y;
			isMouseDragging = true;
			break;

		case sf::Event::MouseButtonReleased:
			isMouseDragging = false;
			break;

		default:
			break;
		}
	}
}

void GameManager::gameLoop() {
	sf::Clock clock;
	const int secondsPerFrame = 1;
	_useOpponentDelay = false;

	// list of players
	auto blackPlayer = std::make_shared<MinimaxPlayer>(Piece::Black, 2);
	auto whitePlayer = std::make_shared<MinimaxPlayer>(Piece::White, 2);

	std::vector<std::shared_ptr<PlayerInterface>> players = { 
		blackPlayer, 
		whitePlayer 
	};

	int playerIdx = 0;

	// run the program as long as the window is open
	while (_window.isOpen())
	{
		// check all the window's events that were triggered since the last iteration of the loop
		pollWindowEvent();

		/*
		// game tick
		sf::Time elapsed = clock.getElapsedTime();
		if (elapsed.asSeconds() < secondsPerFrame) {
			pollWindowEvent();
			continue;
		}
		clock.restart();
		*/

		// clear the window with black color
		_window.clear(sf::Color::Transparent);

		if (!isLive()) {
			// replaying history: show the snapshot, game is paused
			_gameView.renderGameState(_window, _history[_viewIdx]);
		}
		else if (_transition.has_value()) {
			// AI move animation in progress, wait for it to finish before the next turn
			_transition->progress = _transitionClock.getElapsedTime().asSeconds() / kTransitionSeconds;
			if (_transition->progress >= 1.f) {
				_transition.reset();
				_gameView.renderGameState(_window, _othello);
			}
			else {
				_gameView.renderTransition(_window, _transition.value());
			}
		}
		else if (_othello.gameOver()) {
			_gameView.renderGameOver(_window, _othello);
		}
		else {
			// check for human board input
			const std::optional<sf::Vector2i> mouseClickPos = getMouseClickPos();

			// player does an action
			// for now Human plays Black
			auto player = players[playerIdx];
			const auto gameStepOutcome = gameStep(player, player->getColor() == Piece::Black, mouseClickPos);
			if (gameStepOutcome == GameStepOutcome::Action) {
				playerIdx++;
				playerIdx %= 2;
			}

			if (_transition.has_value()) {
				_gameView.renderTransition(_window, _transition.value());
			}
			else {
				_gameView.renderGameState(_window, _othello, _hints);
			}
		}

		const OthelloBoard& displayed = isLive() ? _othello : _history[_viewIdx];
		_gameView.renderHistoryBar(_window, displayed, _viewIdx, _history.size() - 1, isLive());
		_window.display();
	}
}