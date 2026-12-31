cmake_minimum_required (VERSION 3.16)

# game rules: board and game state, no graphics
add_library (othello_lib "OthelloBoard.cpp" "OthelloBoard.h" "Game.cpp" "Game.h")
target_include_directories (othello_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# console demo, plays a random game
add_executable (othello "OthelloCpp.cpp" "OthelloCpp.h")
target_link_libraries (othello PRIVATE othello_lib)
