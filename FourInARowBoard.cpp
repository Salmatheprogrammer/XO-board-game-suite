#include "FourInARowBoard.h"
#include <algorithm>
#include <cstdlib>
#include <limits>
#include <iostream>

using namespace std;

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {

    int col = move.get_y();

    if (col < 0 || col >= 7)
        return false;

    for (int row = 5; row >= 0; row--) {

        if (board[row][col] == BLANK) {
            board[row][col] = move.get_symbol();
            n_moves++;
            return true;
        }
    }

    return false;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {

    int col = move.get_y();

    if (col < 0 || col >= 7)
        return false;

    for (int row = 0; row < 6; row++) {
        if (board[row][col] != BLANK) {
            board[row][col] = BLANK;
            n_moves--;
            return true;
        }
    }

    return false;
}

bool FourInARowBoard::has_won(char symbol) const {

    for (int row = 0; row < 6; row++) {
        for (int col = 0; col < 7; col++) {

            if (board[row][col] != symbol)
                continue;

            if (col + 3 < 7 &&
                board[row][col + 1] == symbol &&
                board[row][col + 2] == symbol &&
                board[row][col + 3] == symbol)
                return true;

            if (row + 3 < 6 &&
                board[row + 1][col] == symbol &&
                board[row + 2][col] == symbol &&
                board[row + 3][col] == symbol)
                return true;

            if (row + 3 < 6 && col + 3 < 7 &&
                board[row + 1][col + 1] == symbol &&
                board[row + 2][col + 2] == symbol &&
                board[row + 3][col + 3] == symbol)
                return true;


            if (row + 3 < 6 && col - 3 >= 0 &&
                board[row + 1][col - 1] == symbol &&
                board[row + 2][col - 2] == symbol &&
                board[row + 3][col - 3] == symbol)
                return true;
        }
    }

    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    return has_won(player.get_symbol());
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return make_unique<FourInARowBoard>(*this);
}

vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {

    vector<bgf::Move<char>> moves;

    for (int col = 0; col < 7; col++) {
        if (board[0][col] == BLANK) {
            moves.emplace_back(0, col, symbol);
        }
    }

    return moves;
}

// ==================== Smart AI (minimax) ====================

FourInARowAIPlayer::FourInARowAIPlayer(string name, char symbol)
    : Player<char>(name, symbol, bgf::PlayerType::AI),
      opponent_symbol(symbol == 'X' ? 'O' : 'X') {
}

// Static score of a position that is not finished yet.
// Counts every group of 4 cells: my pieces are good, the opponent's are bad.
int FourInARowAIPlayer::evaluate(const FourInARowBoard& board) const {

    int score = 0;

    // Center column is the most useful one
    for (int row = 0; row < 6; row++) {
        char c = board.get_cell(row, 3);

        if (c == symbol)
            score += 3;
        else if (c == opponent_symbol)
            score -= 3;
    }

    const int dirs[4][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}
    };

    for (int row = 0; row < 6; row++) {
        for (int col = 0; col < 7; col++) {
            for (const auto& d : dirs) {

                int endRow = row + 3 * d[0];
                int endCol = col + 3 * d[1];

                if (endRow < 0 || endRow >= 6 ||
                    endCol < 0 || endCol >= 7)
                    continue;

                int mine = 0;
                int theirs = 0;

                for (int k = 0; k < 4; k++) {
                    char c = board.get_cell(
                        row + k * d[0],
                        col + k * d[1]
                    );

                    if (c == symbol)
                        mine++;
                    else if (c == opponent_symbol)
                        theirs++;
                }

                if (mine > 0 && theirs > 0)
                    continue;

                if (mine == 3)
                    score += 5;
                else if (mine == 2)
                    score += 2;
                else if (theirs == 3)
                    score -= 6;
                else if (theirs == 2)
                    score -= 2;
            }
        }
    }

    return score;
}

int FourInARowAIPlayer::minimax(
    FourInARowBoard& board,
    int depth,
    int alpha,
    int beta,
    bool maximizing
) {

    if (board.has_won(symbol))
        return WIN_SCORE + depth;

    if (board.has_won(opponent_symbol))
        return -WIN_SCORE - depth;

    char turn = maximizing ? symbol : opponent_symbol;

    vector<bgf::Move<char>> moves = board.get_valid_moves(turn);

    if (moves.empty())
        return 0;

    if (depth == 0)
        return evaluate(board);

    stable_sort(moves.begin(), moves.end(),
        [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
            return abs(a.get_y() - 3) < abs(b.get_y() - 3);
        });

    int best = maximizing
        ? numeric_limits<int>::min()
        : numeric_limits<int>::max();

    for (const auto& move : moves) {

        board.update_board(move);

        int value = minimax(
            board,
            depth - 1,
            alpha,
            beta,
            !maximizing
        );

        board.undo_move(move);

        if (maximizing) {
            best = max(best, value);
            alpha = max(alpha, best);
        }
        else {
            best = min(best, value);
            beta = min(beta, best);
        }

        if (beta <= alpha)
            break;
    }

    return best;
}

optional<bgf::Move<char>> FourInARowAIPlayer::choose_move() {

    const bgf::Board<char>* current = this->get_board_ptr();

    if (!current)
        return nullopt;

    // Work on a clone so the real game is never touched
    unique_ptr<bgf::Board<char>> cloned = current->clone();

    FourInARowBoard* game =
        dynamic_cast<FourInARowBoard*>(cloned.get());

    if (!game)
        return nullopt;

    vector<bgf::Move<char>> moves =
        game->get_valid_moves(symbol);

    if (moves.empty())
        return nullopt;

    stable_sort(moves.begin(), moves.end(),
        [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
            return abs(a.get_y() - 3) < abs(b.get_y() - 3);
        });

    int bestScore = numeric_limits<int>::min();

    bgf::Move<char> bestMove = moves[0];

    for (const auto& move : moves) {

        game->update_board(move);

        int score = minimax(
            *game,
            MAX_DEPTH - 1,
            bestScore,
            numeric_limits<int>::max(),
            false
        );

        game->undo_move(move);

        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
        }
    }

    return bestMove;
}

// ==================== Console UI ====================

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(4) {
}

array<shared_ptr<bgf::Player<char>>, 2>
FourInARowConsoleUI::setup_players() {

    auto create_player = [this](const string& label, char symbol)
        -> shared_ptr<bgf::Player<char>> {

        string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );
        }

        if (type == bgf::PlayerType::AI) {
            return make_shared<FourInARowAIPlayer>(
                name, symbol
            );
        }

        return make_shared<bgf::RandomPlayer<char>>(
            name, symbol
        );
    };

    display_message("=== Four in a Row: Players Setup ===");

    auto p1 = create_player("Player 1 (X)", 'X');
    auto p2 = create_player("Player 2 (O)", 'O');

    return { p1, p2 };
}

optional<bgf::Move<char>>
FourInARowConsoleUI::get_human_move(
    const bgf::Player<char>& player
) {

    int col;

    cout << "\n" << player.get_name()
         << " (" << player.get_symbol()
         << "), choose a column (0 to 6): ";

    while (!(cin >> col) || col < 0 || col > 6) {

        cin.clear();

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );

        cout << "Invalid input. Please enter a number between 0 and 6: ";
    }

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n'
    );

    return bgf::Move<char>(0, col, player.get_symbol());
}