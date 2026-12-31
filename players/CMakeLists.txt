cmake_minimum_required (VERSION 3.16)

add_library (players_lib
	"PlayerInterface.h"
	"HumanPlayer.h" "HumanPlayer.cpp"
	"RandomPlayer.h" "RandomPlayer.cpp"
	"MinimaxPlayer.h" "MinimaxPlayer.cpp"
	"HeuristicMinimaxPlayer.h" "HeuristicMinimaxPlayer.cpp"
	"AsyncPlayer.h" "AsyncPlayer.cpp"
)
find_package(Threads REQUIRED)
target_link_libraries(players_lib PUBLIC othello_lib Threads::Threads)
