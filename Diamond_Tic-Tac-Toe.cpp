
#include "Diamond_Tic-Tac-Toe.h"
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <limits>
#include <cstdlib>

// ==================== Diamond Board ====================
DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, BLANK) {
}
// ==================== Diamond Shape ====================

bool DiamondBoard::inside_diamond(int row, int col) const {
    return abs(row - 3) + abs(col - 3) <= 3;
}


// ==================== Update Board ====================

bool DiamondBoard::update_board(const bgf::Move<char>& move) {

    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y))
        return false;

    if (!inside_diamond(x, y))
        return false;

    if (board[x][y] != BLANK)
        return false;

    board[x][y] = sym;
    ++n_moves;

    return true;
}


// ==================== Undo Move ====================

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {

    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (!inside_diamond(x, y))
        return false;

    if (board[x][y] == BLANK)
        return false;

    board[x][y] = BLANK;
    --n_moves;

    return true;
}


// Check Line of three Xs

void DiamondBoard::checkThreesOfX(
    const bgf::Player<char>& player
) const {

    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            threesOfX[i][j].clear();
        }
    }

    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            if (board[i][j] != 'X')
                continue;

            // Horizontal
            if (j + 2 < 7 && inside_diamond(i, j) && inside_diamond(i, j + 1) &&
                inside_diamond(i, j + 2) && board[i][j + 1] == 'X' && board[i][j + 2] == 'X') {

                threesOfX[i][j].insert({1, Direction::Horizontal});
                threesOfX[i][j + 1].insert({1, Direction::Horizontal});
                threesOfX[i][j + 2].insert({1, Direction::Horizontal});
            }
            // Vertical
            if (i + 2 < 7 && inside_diamond(i, j) && inside_diamond(i + 1, j) &&
                inside_diamond(i + 2, j) && board[i + 1][j] == 'X' && board[i + 2][j] == 'X') {

                threesOfX[i][j].insert({1, Direction::Vertical});
                threesOfX[i + 1][j].insert({1, Direction::Vertical});
                threesOfX[i + 2][j].insert({1, Direction::Vertical});
            }
            // Main Diagonal:
            if (i + 2 < 7 && j + 2 < 7 &&
                inside_diamond(i, j) && inside_diamond(i + 1, j + 1) &&
                inside_diamond(i + 2, j + 2) && board[i + 1][j + 1] == 'X' && board[i + 2][j + 2] == 'X') {

                threesOfX[i][j].insert({1, Direction::MainDiagonal});
                threesOfX[i + 1][j + 1].insert({1, Direction::MainDiagonal});
                threesOfX[i + 2][j + 2].insert({1, Direction::MainDiagonal});
            }
            // Anti Diagonal:
            if (i + 2 < 7 && j - 2 >= 0 &&
                inside_diamond(i, j) && inside_diamond(i + 1, j - 1) &&
                inside_diamond(i + 2, j - 2) && board[i + 1][j - 1] == 'X' && board[i + 2][j - 2] == 'X') {

                threesOfX[i][j].insert({1, Direction::AntiDiagonal});
                threesOfX[i + 1][j - 1].insert({1, Direction::AntiDiagonal});
                threesOfX[i + 2][j - 2].insert({1, Direction::AntiDiagonal});
            }
        }
    }
}


//Check line of four Xs
void DiamondBoard::checkFoursOfX(
    const bgf::Player<char>& player
) const {

    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            foursOfX[i][j].clear();
        }
    }

    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {

            if (board[i][j] != 'X')
                continue;

            // Horizontal
            if (j + 3 < 7 && inside_diamond(i, j) && inside_diamond(i, j + 1) &&
                inside_diamond(i, j + 2) && inside_diamond(i, j + 3) &&
                board[i][j + 1] == 'X' && board[i][j + 2] == 'X' && board[i][j + 3] == 'X') {

                foursOfX[i][j].insert({1, Direction::Horizontal});
                foursOfX[i][j + 1].insert({1, Direction::Horizontal});
                foursOfX[i][j + 2].insert({1, Direction::Horizontal});
                foursOfX[i][j + 3].insert({1, Direction::Horizontal});
            }
            // Vertical
            if (i + 3 < 7 &&
                inside_diamond(i, j) && inside_diamond(i + 1, j) &&
                inside_diamond(i + 2, j) && inside_diamond(i + 3, j) &&
                board[i + 1][j] == 'X' && board[i + 2][j] == 'X' && board[i + 3][j] == 'X') {

                foursOfX[i][j].insert({1, Direction::Vertical});
                foursOfX[i + 1][j].insert({1, Direction::Vertical});
                foursOfX[i + 2][j].insert({1, Direction::Vertical});
                foursOfX[i + 3][j].insert({1, Direction::Vertical});
            }
            // Main Diagonal
            if (i + 3 < 7 && j + 3 < 7 &&
                inside_diamond(i, j) && inside_diamond(i + 1, j + 1) &&
                inside_diamond(i + 2, j + 2) && inside_diamond(i + 3, j + 3) &&
                board[i + 1][j + 1] == 'X' && board[i + 2][j + 2] == 'X' && board[i + 3][j + 3] == 'X') {

                foursOfX[i][j].insert({1, Direction::MainDiagonal});
                foursOfX[i + 1][j + 1].insert({1, Direction::MainDiagonal});
                foursOfX[i + 2][j + 2].insert({1, Direction::MainDiagonal});
                foursOfX[i + 3][j + 3].insert({1, Direction::MainDiagonal});
            }
            // Anti Diagonal
            if (i + 3 < 7 && j - 3 >= 0 &&
                inside_diamond(i, j) && inside_diamond(i + 1, j - 1) &&
                inside_diamond(i + 2, j - 2) && inside_diamond(i + 3, j - 3) &&
                board[i + 1][j - 1] == 'X' && board[i + 2][j - 2] == 'X' && board[i + 3][j - 3] == 'X') {

                foursOfX[i][j].insert({1, Direction::AntiDiagonal});
                foursOfX[i + 1][j - 1].insert({1, Direction::AntiDiagonal});
                foursOfX[i + 2][j - 2].insert({1, Direction::AntiDiagonal});
                foursOfX[i + 3][j - 3].insert({1, Direction::AntiDiagonal});
            }
        }
    }
}


//check line of three Os
void DiamondBoard::checkThreesOfO(
    const bgf::Player<char>& player
) const {

    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            threesOfO[i][j].clear();
        }
    }

    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {

            if (board[i][j] != 'O')
                continue;

            // Horizontal
            if (j + 2 < 7 && inside_diamond(i, j) && inside_diamond(i, j + 1) &&
                inside_diamond(i, j + 2) && board[i][j + 1] == 'O' && board[i][j + 2] == 'O') {
                threesOfO[i][j].insert({1, Direction::Horizontal});
                threesOfO[i][j + 1].insert({1, Direction::Horizontal});
                threesOfO[i][j + 2].insert({1, Direction::Horizontal});
            }


            // Vertical
            if (i + 2 < 7 && inside_diamond(i, j) && inside_diamond(i + 1, j)
                && inside_diamond(i + 2, j) && board[i + 1][j] == 'O' && board[i + 2][j] == 'O') {
                threesOfO[i][j].insert({1, Direction::Vertical});
                threesOfO[i + 1][j].insert({1, Direction::Vertical});
                threesOfO[i + 2][j].insert({1, Direction::Vertical});
            }
            // Main Diagonal
            if (i + 2 < 7 && j + 2 < 7 && inside_diamond(i, j) &&
                inside_diamond(i + 1, j + 1) && inside_diamond(i + 2, j + 2) &&
                board[i + 1][j + 1] == 'O' && board[i + 2][j + 2] == 'O') {

                threesOfO[i][j].insert({1, Direction::MainDiagonal});
                threesOfO[i + 1][j + 1].insert({1, Direction::MainDiagonal});
                threesOfO[i + 2][j + 2].insert({1, Direction::MainDiagonal});
            }


            // Anti Diagonal
            if (i + 2 < 7 && j - 2 >= 0 && inside_diamond(i, j) &&
                inside_diamond(i + 1, j - 1) && inside_diamond(i + 2, j - 2) &&
                board[i + 1][j - 1] == 'O' && board[i + 2][j - 2] == 'O') {
                threesOfO[i][j].insert({1, Direction::AntiDiagonal});
                threesOfO[i + 1][j - 1].insert({1, Direction::AntiDiagonal});
                threesOfO[i + 2][j - 2].insert({1, Direction::AntiDiagonal});
            }
        }
    }
}


//check four Os
void DiamondBoard::checkFoursOfO(
    const bgf::Player<char>& player
) const {

    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            foursOfO[i][j].clear();
        }
    }
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {

            if (board[i][j] != 'O')
                continue;

            // Horizontal
            if (j + 3 < 7 && inside_diamond(i, j) && inside_diamond(i, j + 1) &&
                inside_diamond(i, j + 2) && inside_diamond(i, j + 3) &&
                board[i][j + 1] == 'O' && board[i][j + 2] == 'O' && board[i][j + 3] == 'O') {
                foursOfO[i][j].insert({1, Direction::Horizontal});
                foursOfO[i][j + 1].insert({1, Direction::Horizontal});
                foursOfO[i][j + 2].insert({1, Direction::Horizontal});
                foursOfO[i][j + 3].insert({1, Direction::Horizontal});
            }
            //Vertical
            if (i + 3 < 7 &&
                inside_diamond(i, j) &&
                inside_diamond(i + 1, j) &&
                inside_diamond(i + 2, j) &&
                inside_diamond(i + 3, j) &&
                board[i + 1][j] == 'O' &&
                board[i + 2][j] == 'O' &&
                board[i + 3][j] == 'O') {
                foursOfO[i][j].insert({1, Direction::Vertical});
                foursOfO[i + 1][j].insert({1, Direction::Vertical});
                foursOfO[i + 2][j].insert({1, Direction::Vertical});
                foursOfO[i + 3][j].insert({1, Direction::Vertical});
            }
            // Main Diagonal
            if (i + 3 < 7 && j + 3 < 7 &&
                inside_diamond(i, j) &&
                inside_diamond(i + 1, j + 1) &&
                inside_diamond(i + 2, j + 2) &&
                inside_diamond(i + 3, j + 3) &&
                board[i + 1][j + 1] == 'O' &&
                board[i + 2][j + 2] == 'O' &&
                board[i + 3][j + 3] == 'O') {
                foursOfO[i][j].insert({1, Direction::MainDiagonal});
                foursOfO[i + 1][j + 1].insert({1, Direction::MainDiagonal});
                foursOfO[i + 2][j + 2].insert({1, Direction::MainDiagonal});
                foursOfO[i + 3][j + 3].insert({1, Direction::MainDiagonal});
            }
            // Anti Diagonal
            if (i + 3 < 7 && j - 3 >= 0 &&
                inside_diamond(i, j) &&
                inside_diamond(i + 1, j - 1) &&
                inside_diamond(i + 2, j - 2) &&
                inside_diamond(i + 3, j - 3) &&
                board[i + 1][j - 1] == 'O' &&
                board[i + 2][j - 2] == 'O' &&
                board[i + 3][j - 3] == 'O') {
                foursOfO[i][j].insert({1, Direction::AntiDiagonal});
                foursOfO[i + 1][j - 1].insert({1, Direction::AntiDiagonal});
                foursOfO[i + 2][j - 2].insert({1, Direction::AntiDiagonal});
                foursOfO[i + 3][j - 3].insert({1, Direction::AntiDiagonal});
            }
        }
    }
}


// ==================== Is Win ====================
bool DiamondBoard::is_win(
    const bgf::Player<char>& player
) const {
    int sum[7][7] = {};
    char symbol = player.get_symbol();

    if (symbol == 'X') {
        checkThreesOfX(player);
        checkFoursOfX(player);

        for (int i = 0; i < 7; i++) {
            for (int j = 0; j < 7; j++) {
                for (auto pthree = threesOfX[i][j].begin(); pthree != threesOfX[i][j].end(); pthree++) {
                    for (auto four = foursOfX[i][j].begin(); four != foursOfX[i][j].end(); four++) {
                        if (pthree->second != four->second) {
                            sum[i][j] = 2;
                        }
                    }
                }
            }
        }
    }

    else if (symbol == 'O') {
        checkThreesOfO(player);
        checkFoursOfO(player);

        for (int i = 0; i < 7; i++) {
            for (int j = 0; j < 7; j++) {
                for (auto pthree = threesOfO[i][j].begin(); pthree != threesOfO[i][j].end(); pthree++) {
                    for (auto four = foursOfO[i][j].begin(); four != foursOfO[i][j].end(); four++) {
                        if (pthree->second != four->second) {
                            sum[i][j] = 2;
                        }
                    }
                }
            }
        }
    }

    // If a cell has sum> 1, this symbol wins.
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            if (sum[i][j] > 1) {
                return true;
            }
        }
    }
    return false;
}


// ==================== Is Draw ====================
bool DiamondBoard::is_draw(
    const bgf::Player<char>& player
) const {

    return n_moves == 25 && !is_win(player);
}


// ==================== Clone ====================
unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return make_unique<DiamondBoard>(*this);
}
// ==================== Get Valid Moves ====================

vector<bgf::Move<char>> DiamondBoard::get_valid_moves(
    char symbol
) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {

            if (inside_diamond(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


// ==================== DiamondSimplePlayer ====================

DiamondSimplePlayer::DiamondSimplePlayer(
    string name,
    char symbol
)
    : bgf::Player<char>(
        std::move(name),
        symbol,
        bgf::PlayerType::AI
    ) {
}


char DiamondSimplePlayer::opponent_symbol() const {

    return (this->symbol == 'X') ? 'O' : 'X';
}


// Try a move on the board, check if it wins, then undo it.
bool DiamondSimplePlayer::wins_with(
    bgf::Board<char>& sim_board,
    const bgf::Move<char>& move,
    char sym
) const {

    bgf::Player<char> probe(
        "Probe",
        sym,
        bgf::PlayerType::AI
    );

    sim_board.update_board(move);
    bool win = sim_board.is_win(probe);
    sim_board.undo_move(move);

    return win;
}


// ==================== Choose Move ====================

optional<bgf::Move<char>>
DiamondSimplePlayer::choose_move() {
    const bgf::Board<char>* board =
        this->get_board_ptr();

    if (!board)
        return nullopt;

    unique_ptr<bgf::Board<char>> sim_board =
        board->clone();

    if (!sim_board)
        return nullopt;

    vector<bgf::Move<char>> candidates =
        sim_board->get_valid_moves(this->symbol);

    if (candidates.empty())
        return nullopt;

    // Step 1: play a move that wins immediately.
    for (const auto& move : candidates) {

        if (wins_with(*sim_board, move, this->symbol))
            return move;
    }

    // Step 2: block a move that would make the opponent win.
    for (const auto& opp_move :
         sim_board->get_valid_moves(opponent_symbol())) {

        if (wins_with(*sim_board, opp_move, opponent_symbol())) {

            return bgf::Move<char>(
                opp_move.get_x(),
                opp_move.get_y(),
                this->symbol
            );
        }
    }

    // Step 3: choose a move closest to the center.
    int best_distance = 100;
    vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {
        int distance = abs(move.get_x() - 3) + abs(move.get_y() - 3);

        if (distance < best_distance) {
            best_distance = distance;
            best_moves.clear();
            best_moves.push_back(move);
        }
        else if (distance == best_distance) {
            best_moves.push_back(move);
        }
    }

    return best_moves[rand() % best_moves.size()];
}


// ==================== XOConsoleUI ====================
DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(7) {
          }
          array<shared_ptr<bgf::Player<char>>, 2>
          DiamondConsoleUI::setup_players() {

              auto create_player =[this](const string& label, char symbol)-> shared_ptr<bgf::Player<char>> {
                      string name = prompt_player_name(label);
                      bgf::PlayerType type =prompt_player_type(label);

                      switch (type) {
                          case bgf::PlayerType::RANDOM:
                              return make_shared<bgf::RandomPlayer<char>>(name, symbol);

                          case bgf::PlayerType::AI:
                              return make_shared<DiamondSimplePlayer>(name, symbol);

                          case bgf::PlayerType::HUMAN:
                          default:
                              return make_shared<bgf::Player<char>>(name,symbol,bgf::PlayerType::HUMAN);
                      }
              };
              return {create_player("Player X", 'X'),create_player("Player O", 'O')};
          }


// ==================== Human Move ====================

          optional<bgf::Move<char>>
          DiamondConsoleUI::get_human_move(
              const bgf::Player<char>& player) {
              int x, y;

              cout << "\n"
                   << player.get_name()
                   << " (" << player.get_symbol()
                   << "), enter x and y (0 to 6): ";

              while (
                  !(cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6 || !(abs(x - 3) + abs(y - 3) <= 3)) {
                  cin.clear();
                  cin.ignore(
                      numeric_limits<streamsize>::max(), '\n');
                  cout << "Invalid position. Enter coordinates "
                       << "inside the diamond (0 to 6): ";
              }
              return bgf::Move<char>(x,y,player.get_symbol());
          }


// Displaying the diamond shape board grid
void DiamondConsoleUI::display_board_matrix(
const vector<vector<char>>& matrix
) const {

    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    auto inside = [](int r, int c) {
        return abs(r - 3) + abs(c - 3) <= 3;
    };

    auto print_line = [&](int row_above, int row_below) {
        cout << "   ";
        for (int j = 0; j < cols; ++j) {
            bool draw =
                (row_above >= 0   && inside(row_above, j)) ||
                (row_below < rows && inside(row_below, j));

            cout << string(cell_width + 2, draw ? '-' : ' ');
        }
        cout << "\n";
    };

    cout << "\n    ";
    for (int j = 0; j < cols; ++j) {
        cout << setw(cell_width + 1) << j;
    }
    cout << "\n";
    print_line(-1, 0);

    for (int i = 0; i < rows; ++i) {

        cout << setw(2) << i << " ";
        cout << (inside(i, 0) ? '|' : ' ');

        for (int j = 0; j < cols; ++j) {

            if (inside(i, j)) {
                cout << setw(cell_width) << matrix[i][j] << " |";
            }
            else {
                bool next_inside = (j + 1 < cols) && inside(i, j + 1);

                cout << string(cell_width + 1, ' ')
                     << (next_inside ? '|' : ' ');
            }
        }
        cout << "\n";
        print_line(i, i + 1);
    }
    cout << endl;
}
