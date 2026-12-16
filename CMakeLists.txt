cmake_minimum_required(VERSION 4.1)
project(XO-board-game-suite)

set(CMAKE_CXX_STANDARD 20)

add_executable(OOP_a3_test main.cpp
        BoardGame_Framework.h
        Numerical_Tic-Tac-Toe.h
        Numerical_Tic-Tac-Toe.cpp
        MemoryBoard.h
        MemoryBoard.cpp
        _5x5_Tic_Tac_Toe.cpp
        _5x5_Tic_Tac_Toe.h
        wordTic_Tac_toe.cpp
        wordTic_Tac_toe.h
        Misere_Tic-Tac-Toe.h
        Misere_Tic-Tac-Toe.cpp
        SUS_Game.cpp
        SUS_Game.h
        FourInARowBoard.cpp
        FourInARowBoard.h
        infinity_Tic_Tac_Toe.cpp
        infinity_Tic_Tac_Toe.h
        Pyramid_xo.cpp
        Pyramid_xo.h
        four_by_four.cpp
        four_by_four.h
)

