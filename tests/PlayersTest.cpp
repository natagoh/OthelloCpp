#include <gtest/gtest.h>
#include <algorithm>
#include "../othello/Game.h"
#include "../players/HumanPlayer.h"
#include "../players/RandomPlayer.h"

TEST(HumanPlayerTest, WaitsForClick) {
	HumanPlayer human(Piece::Black);
	OthelloBoard board;
	EXPECT_TRUE(human.isHuman());
	EXPECT_FALSE(human.getNextAction(board).has_value());
}

TEST(HumanPlayerTest, LegalClickBecomesMove) {
	HumanPlayer human(Piece::Black);
	OthelloBoard board;
	human.onSquareClicked(2, 3);
	const auto action = human.getNextAction(board);
	ASSERT_TRUE(action.has_value());
	EXPECT_EQ(*action, std::make_tuple(2, 3, Piece::Black));
	// the click is used up
	EXPECT_FALSE(human.getNextAction(board).has_value());
}

TEST(HumanPlayerTest, IllegalClickIsIgnored) {
	HumanPlayer human(Piece::Black);
	OthelloBoard board;
	human.onSquareClicked(0, 0);
	EXPECT_FALSE(human.getNextAction(board).has_value());
}

TEST(RandomPlayerTest, SameSeedSameGame) {
	auto playGame = [](unsigned seed) {
		RandomPlayer black(Piece::Black, seed);
		RandomPlayer white(Piece::White, seed + 1);
		Game game;
		while (!game.isOver()) {
			RandomPlayer& player = game.currentPlayer() == Piece::Black ? black : white;
			game.play(*player.getNextAction(game.board()));
		}
		return game.history();
	};
	EXPECT_EQ(playGame(42), playGame(42));
}

// plays many random games to the end: every move must be legal (play() throws otherwise)
TEST(RandomPlayerTest, PlaysLegalGamesToCompletion) {
	for (unsigned seed = 0; seed < 50; seed++) {
		RandomPlayer black(Piece::Black, seed);
		RandomPlayer white(Piece::White, seed + 1000);
		Game game;
		while (!game.isOver()) {
			RandomPlayer& player = game.currentPlayer() == Piece::Black ? black : white;
			const auto action = player.getNextAction(game.board());
			ASSERT_TRUE(action.has_value());
			ASSERT_NO_THROW(game.play(*action));
		}
		const auto [b, w] = game.board().getScore();
		EXPECT_LE(b + w, 64);
	}
}

// ---- AsyncPlayer ----

#include <chrono>
#include <thread>
#include "../players/AsyncPlayer.h"
#include "../players/MinimaxPlayer.h"

namespace {
	// polls like the game loop does, until a move comes back or we give up
	std::optional<Action> pollUntilReady(PlayerInterface& player, const OthelloBoard& board) {
		for (int i = 0; i < 2000; i++) {
			if (auto action = player.getNextAction(board)) return action;
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
		return std::nullopt;
	}
}

TEST(AsyncPlayerTest, ReturnsSameMoveAsWrappedPlayer) {
	OthelloBoard board;
	MinimaxPlayer direct(Piece::Black, 3);
	AsyncPlayer async(std::make_unique<MinimaxPlayer>(Piece::Black, 3));

	EXPECT_EQ(async.getColor(), Piece::Black);
	EXPECT_FALSE(async.isHuman());
	EXPECT_FALSE(async.getNextAction(board).has_value()); // first poll only starts the search
	EXPECT_EQ(pollUntilReady(async, board), direct.getNextAction(board));
}

TEST(AsyncPlayerTest, IgnoresAnswerForDifferentPosition) {
	OthelloBoard start;
	OthelloBoard moved = start;
	moved.performAction(std::make_tuple(2, 3, Piece::Black));

	AsyncPlayer async(std::make_unique<MinimaxPlayer>(Piece::White, 2));
	async.getNextAction(start); // search starts for `start`
	while (async.isThinking()) std::this_thread::sleep_for(std::chrono::milliseconds(1));

	// asked about a different board: the stale answer is dropped, a new search starts
	EXPECT_FALSE(async.getNextAction(moved).has_value());
	const auto action = pollUntilReady(async, moved);
	ASSERT_TRUE(action.has_value());
	EXPECT_TRUE(moved.isValidAction(*action));
}

TEST(AsyncPlayerTest, ClosingDoesNotWaitOutTheTimeBudget) {
	const auto start = std::chrono::steady_clock::now();
	{
		auto inner = std::make_unique<MinimaxPlayer>(Piece::Black, 1);
		inner->setTimeBudget(std::chrono::seconds(60));
		AsyncPlayer async(std::move(inner));
		async.getNextAction(OthelloBoard()); // starts a 60 s search
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	} // ~AsyncPlayer stops it
	EXPECT_LT(std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(), 1.0);
}
