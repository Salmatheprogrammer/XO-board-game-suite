#include "wordTic_Tac_toe.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <fstream>
#include <string>
using namespace std;
// ==================== WordXOBoard ====================

WordXOBoard::WordXOBoard()
    : bgf::Board<char>(3, 3, BLANK) { loadDict(); }

void WordXOBoard::loadDict() {
    if (!isLoaded) {
        ifstream dict_file("dic.txt");
        if (!dict_file) { cout<<" error:The dictionary can not be loaded\n";  return;}

        string word;
        while (getline(dict_file,word)) {
            dict.insert(word);
        }
        isLoaded=true;
    }
}

bool WordXOBoard::update_board(const bgf::Move<char>& move) {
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

bool WordXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordXOBoard::isValidWord( string & word) const  {
    string reverse(word.rbegin(), word.rend());

    if (dict.find(reverse) != dict.end() ||
        dict.find(word) != dict.end()) {
        return true;
    }
    return false;
}

bool WordXOBoard::is_win(const bgf::Player<char>& player) const {
    string word;
    for (int i = 0; i < rows; ++i) {
        //rows checking
        if (board[i][0] != BLANK && board[i][1] != BLANK && board[i][2] != BLANK) {
            for (int j = 0; j < columns; ++j) { word+=board[i][j]; }
            if (isValidWord(word)) {return true;}
            word="";
        }

        //columns checking
        if (board[0][i] != BLANK && board[1][i] != BLANK && board[2][i] != BLANK) {
            for (int j = 0; j < columns; ++j) { word+=board[j][i]; }
            if (isValidWord(word)) {return true;}
            word="";
        }
    }
    //left diagonal
    if (board[0][0] != BLANK && board[1][1] != BLANK && board[2][2] != BLANK) {
        for (int j = 0; j < 3 ; ++j) { word+=board[j][j]; }
        if (isValidWord(word)) {return true;}
        word="";
    }
    //right diagonal
    if (board[0][2] != BLANK && board[1][1] != BLANK && board[2][0] != BLANK) {
        word+=board[0][2];
        word+=board[1][1];
        word+=board[2][0];
        if (isValidWord(word)) {return true;}
        word="";
    }
    return false;
}

bool WordXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordXOBoard::clone() const {
    return std::make_unique<WordXOBoard>(*this);
}

std::vector<bgf::Move<char>> WordXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (char c='A'; c <='Z'; ++c)
                    moves.emplace_back(i, j, c);
            }
        }
    }
    return moves;
}

// ==================== XOMinimaxPlayer ====================
WordXOMinimaxPlayer::WordXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI){}

int WordXOMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {

    // A word on the board means the player who moved last just won.
    // If it's the opponent's turn now, then I made the last move -> good for me.
    if (sim_board.is_win(*this)) {
        return is_maximizing ? -10 : +10;
    }

    // Board full (draw) or we looked far enough ahead -> neutral score
    if (sim_board.get_n_moves() == 9 || depth == MAX_DEPTH) {
        return 0;
    }

    if (is_maximizing) {
        // My turn: pick the highest score
        int best_score = -100;
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);                                      // try the move
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);                                         // take it back
        }
        return best_score;
    }
    else {
        // Opponent's turn: assume he picks the lowest score (worst for me)
        int best_score = 100;
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> WordXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    // Work on a copy so the real game board is never changed
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = -100;
    std::vector<bgf::Move<char>> best_moves;   // all moves that share the best score

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, false);   // now it's the opponent's turn
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        }
        else if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    // Choose randomly among the equally good moves
    static std::mt19937 rng{ std::random_device{}() };
    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}

// ==================== XOConsoleUI ====================

WordXOConsoleUI::WordXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<WordXOMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char chosenLetter;

    std::cout << "\n" << player.get_name() << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    std::cout << "\n" << "Enter letter from A to Z : ";

    while (!(std::cin >> chosenLetter) || chosenLetter < 'A' || chosenLetter > 'z'
                                       || (chosenLetter >'Z' && chosenLetter <'a') ) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter letter from A to Z : ";
    }
    if (chosenLetter >='a' && chosenLetter <='z') {
        chosenLetter= toupper(chosenLetter);
    }

    return bgf::Move<char>(x, y, chosenLetter);
}