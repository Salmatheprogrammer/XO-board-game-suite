#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    bool has_won(char symbol) const; 

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


class FourInARowAIPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 6;     // how many moves ahead the AI looks
    static constexpr int WIN_SCORE = 1000000;

    char opponent_symbol;

    int evaluate(const FourInARowBoard& board) const;
    int minimax(FourInARowBoard& board, int depth, int alpha, int beta, bool maximizing);

public:
    FourInARowAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player
    ) override;
};