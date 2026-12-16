#include "Pyramid_xo.h"
#include <algorithm>
#include <iostream>
#include <limits>
using namespace std;
// ==================== PyramidBoard ====================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, BLANK) {
        board[0][0] = INVALID;
        board[0][1] = INVALID;
        board[0][3] = INVALID;
        board[0][4] = INVALID;
        board[1][0] = INVALID;
        board[1][4] = INVALID;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    
    if ((board[1][1] == s  && board[1][2] == s && board[1][3] == s) ||
        (board[0][2] == s && board[1][2] == s && board[2][2] == s) || (board[2][0] == s && board[2][1] == s && board[2][2] == s) || (board[2][1] == s && board[2][2] == s  && board[2][3] == s ) || (board[2][2] == s && board[2][3] == s  && board[2][4] == s ) || (board[0][2] == s && board[1][1] == s  && board[2][1] == s ) || (board[0][2] == s  && board[1][3] == s && board[2][4] == s)){
        return true;
    }

    return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return ::make_unique<PyramidBoard>(*this);
}

vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== PyramidMinimaxPlayer ====================

PyramidMinimaxPlayer::PyramidMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {
}

char PyramidMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int PyramidMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}
 
optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== XOConsoleUI ====================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return make_shared<PyramidMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x (0 to 2) and y (0 to 4): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
void PyramidConsoleUI::display_board_matrix(const vector<vector<char>>& matrix) const {
        cout << "\n";

    for (int i = 0; i < 3; ++i) {
        cout << i << "  ";

        for (int j = 0; j < 5; ++j) {
            if (matrix[i][j] == PyramidBoard::INVALID) {
                cout << "    ";
            }
            else {
                cout << "[" << matrix[i][j] << "] ";
            }
        }
    
        cout << "\n";
    }
}

    