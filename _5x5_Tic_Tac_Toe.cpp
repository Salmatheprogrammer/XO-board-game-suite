
#include "_5x5_Tic_Tac_Toe.h"
_5x5XOBoard::_5x5XOBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool _5x5XOBoard::update_board(const bgf::Move<char>& move) {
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

bool _5x5XOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int _5x5XOBoard :: count3InRow (char sym) const {
    int counter = 0;
    for (int i = 0; i < 5; ++i) {

        //to loop for the possible horizontal three-in-a-row sequences
        for (int j = 0; j <3; ++j) {
            // 15 horizontal possible seq (3 in each row)
            if (board[i][j] == sym && board[i][j + 1] == sym && board[i][j + 2] == sym)
                counter++;
            // 15 vertical possible seq  (3 in each col)
            if (board[j][i] == sym && board[j + 1][i] == sym && board[j + 2][i] == sym)
                counter++;
        }
    }
    for (int j = 0; j < 3; ++j) {
       for (int i = 0; i < 3; ++i) {
           //9 possible diagonals from left
           if (board[j][i]==sym && board[j+1][i+1]==sym && board[j+2][i+2]==sym )
               counter++;
           // 9 possible diagonals from up right
           if (
               board[j][4-i]==sym && board[j+1][3-i]==sym && board[j+2][2-i]==sym )
               counter++;
       }

    }
    return counter;
}

// Counts windows of 3 cells that hold 2 of sym + 1 blank (a one-move threat)
int _5x5XOBoard::countTwoAndBlank(char sym) const {
    static const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int counter = 0;

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            for (const auto& d : dirs) {
                // skip windows that go outside the board
                if (!in_bounds(i + 2 * d[0], j + 2 * d[1])) continue;

                int mine = 0, blanks = 0;
                for (int k = 0; k < 3; ++k) {
                    char c = board[i + k * d[0]][j + k * d[1]];
                    if (c == sym) mine++;
                    else if (c == BLANK) blanks++;
                }
                if (mine == 2 && blanks == 1) counter++;
            }
        }
    }
    return counter;
}

// Heuristic used when the search depth runs out (higher = better for aiSymbol)
int _5x5XOBoard::evaluate(char aiSymbol) const {
    char opp = (aiSymbol == 'X') ? 'O' : 'X';
    return (count3InRow(aiSymbol) - count3InRow(opp)) * 10
         + countTwoAndBlank(aiSymbol)
         - countTwoAndBlank(opp) * 3;
}

bool _5x5XOBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves==24) {
        char sym = player.get_symbol();
        char opponentSym =(sym=='X') ? 'O' : 'X';
        int playerSeqs= count3InRow(sym);
        int opponentSeqs= count3InRow(opponentSym);

        if (playerSeqs > opponentSeqs) {
            return true;
        }
    }
    return false;
}

bool _5x5XOBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves == 24) {
        char sym = player.get_symbol();
        char opponentSym = (sym == 'X') ? 'O' : 'X';

        int playerSeqs = count3InRow(sym);
        int opponentSeqs = count3InRow(opponentSym);

        if (playerSeqs < opponentSeqs)
            return true;
    }

    return false;
}

bool _5x5XOBoard::is_draw(const bgf::Player<char>& player) const {

    if (n_moves==24) {
        char sym = player.get_symbol();
        char opponentSym =(sym=='X') ? 'O' : 'X';
        int playerSeqs= count3InRow(sym);
        int opponentSeqs= count3InRow(opponentSym);

        if (playerSeqs == opponentSeqs) {
            return true;
        }
    }
    return false;
}


std::vector<bgf::Move<char>> _5x5XOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
std::unique_ptr<bgf::Board<char>> _5x5XOBoard::clone() const {
    return std::make_unique<_5x5XOBoard>(*this);
}


//----------------------------------smart AI------------------------------------

_5x5XOMinimaxPlayer::_5x5XOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char _5x5XOMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int _5x5XOMinimaxPlayer::minimax(_5x5XOBoard& b, int depth, int alpha, int beta, bool maximizing) const {
    // Game over (24 moves): the real result is the difference in 3-in-a-row counts
    if (b.get_n_moves() == 24)
        return (b.count3InRow(this->symbol) - b.count3InRow(opponent_symbol())) * 1000;

    // Search depth exhausted: estimate the position
    if (depth == 0)
        return b.evaluate(this->symbol);

    char turn = maximizing ? this->symbol : opponent_symbol();
    int best = maximizing ? std::numeric_limits<int>::min()
                          : std::numeric_limits<int>::max();

    for (const auto& move : b.get_valid_moves(turn)) {
        b.update_board(move);
        int score = minimax(b, depth - 1, alpha, beta, !maximizing);
        b.undo_move(move);

        if (maximizing) {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }
        if (beta <= alpha) break;   // alpha-beta cut-off
    }
    return best;
}

std::optional<bgf::Move<char>> _5x5XOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    // Work on a private copy so the real game board is never touched
    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim = dynamic_cast<_5x5XOBoard*>(cloned.get());
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    // Few cells left -> search to the end; otherwise a limited depth
    int empty_cells = 25 - sim->get_n_moves();
    int depth = (empty_cells <= 9) ? empty_cells : 5;

    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {
        sim->update_board(move);
        int score = minimax(*sim, depth - 1,
                            std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(), false);
        sim->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        } else if (score == best_score) {
            best_moves.push_back(move);   // keep ties
        }
    }

    // Pick randomly among equally good moves so the AI isn't predictable
    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}



//-------------------------------consoleUI-----------------------------------------------


_5x5XOConsoleUI::_5x5XOConsoleUI()
    : bgf::ConsoleUI<char>(5) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> _5x5XOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<_5x5XOMinimaxPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> _5x5XOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
