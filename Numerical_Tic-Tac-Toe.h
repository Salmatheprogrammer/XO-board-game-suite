# pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace std;
using namespace bgf;

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
    static constexpr int EVEN =0; //2,4,6,8 "4 nums"
    static constexpr int ODD =1; //1,3,5,7,9 "5 nums"
public:
    NumericalConsoleUI();
    static vector <int> currentNumsEven;
    static vector <int> currentNumsOdd;
    optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
    array<shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    void display_board_matrix(const vector<vector<int>>& matrix) const override;

};

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    bool usedNumbers[10] = {};

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};