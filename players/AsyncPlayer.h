#pragma once

#include "PlayerInterface.h"
#include <future>
#include <memory>

// Runs another player's getNextAction on a background thread so a slow search
// doesn't freeze the window. Each poll returns nullopt until the move is ready.
//
// The wrapped player is only ever called from one background task at a time.
class AsyncPlayer : public PlayerInterface {
private:
	// declared first so it is destroyed last: ~future waits for the task using it
	std::unique_ptr<PlayerInterface> _inner;
	std::future<std::optional<Action>> _pending;
	OthelloBoard _pendingBoard; // position the pending search was started for

public:
	explicit AsyncPlayer(std::unique_ptr<PlayerInterface> inner);

	// stops a search that is still running and waits for it to return
	~AsyncPlayer() override;

	std::optional<Action> getNextAction(const OthelloBoard& board) override;
	Piece getColor() const override;

	// true while a search is running in the background
	bool isThinking() const;
};
