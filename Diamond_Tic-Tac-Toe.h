
#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <map>
#include <limits>
#include <cstdlib>

using namespace std;

enum class Direction {
    Horizontal,
    Vertical,
    MainDiagonal,
    AntiDiagonal
};

class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';



public:
    DiamondBoard();

    mutable multimap<int, Direction> threesOfX[7][7];
    mutable multimap<int, Direction> foursOfX[7][7];
    mutable multimap<int, Direction> threesOfO[7][7];
    mutable multimap<int, Direction> foursOfO[7][7];

    bool inside_diamond(int row, int col) const;
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    void checkThreesOfX(const bgf::Player<char>& player) const;
    void checkThreesOfO(const bgf::Player<char>& player) const;
    void checkFoursOfX(const bgf::Player<char>& player) const;
    void checkFoursOfO(const bgf::Player<char>& player) const;



    unique_ptr<bgf::Board<char>> clone() const override;

    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


class DiamondSimplePlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;

    bool wins_with(
        bgf::Board<char>& sim_board,
        const bgf::Move<char>& move,
        char sym
    ) const;

public:
    DiamondSimplePlayer(string name, char symbol);

    optional<bgf::Move<char>> choose_move() override;
};


class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const vector<vector<char>>& board) const override;
};
