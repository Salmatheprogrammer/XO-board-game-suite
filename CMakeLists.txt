cmake_minimum_required(VERSION 4.1)
project(OOP_A3_Part1)

set(CMAKE_CXX_STANDARD 20)

add_executable(OOP_a3_test main.cpp
        BoardGame_Framework.h
        Numerical_Tic-Tac-Toe.h
        Numerical_Tic-Tac-Toe.cpp
        MemoryBoard.h
        MemoryBoard.cpp
)

