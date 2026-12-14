#pragma once

#include "BoardGame_Framework.h"
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include<array>

class SUS_Game : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int score1 = 0;
    int score2 = 0;
    char player1Symbol;
    char player2Symbol;
    int count_SUS() const;
    void update_score(char symbol, int delta);
public:
    SUS_Game();
    void set_player_symbols(char symbol1, char symbol2);
    int get_score(char symbol) const; // used by the AI

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// stores the opponent symbol, and overrides choose_move() using minimax.
class SUSSmartAIPlayer : public bgf::Player<char>
{
private:
    char opponent_symbol;
    int minimax(SUS_Game& game, char turn, int alpha, int beta);
public:
    SUSSmartAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};
class SUSConsoleUI : public bgf::ConsoleUI<char>
{
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
    setup_players() override;

    std::optional<bgf::Move<char>>
    get_human_move(const bgf::Player<char>& player) override;
};
