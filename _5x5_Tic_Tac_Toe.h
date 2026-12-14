#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class _5x5XOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    _5x5XOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    int count3InRow (char sym) const;
    int countTwoAndBlank(char sym) const;
    int evaluate(char aiSymbol) const;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class _5x5XOMinimaxPlayer : public bgf::Player<char> {
private:
    std::mt19937 rng{ std::random_device{}() };

    char opponent_symbol() const;
    int minimax(_5x5XOBoard& b, int depth, int alpha, int beta, bool maximizing) const;

public:
    _5x5XOMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};


class _5x5XOConsoleUI : public bgf::ConsoleUI<char> {
public:
    _5x5XOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};


