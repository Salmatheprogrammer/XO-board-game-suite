#include "SUS_Game.h"
#include <vector>
#include <limits>
#include <algorithm>
using namespace std;
SUS_Game::SUS_Game()
    : bgf::Board<char>(3, 3, BLANK)
{
    player1Symbol = 'S';
    player2Symbol = 'U';
}

void SUS_Game::set_player_symbols(char symbol1, char symbol2)
{
    player1Symbol = symbol1;
    player2Symbol = symbol2;
}

int SUS_Game::get_score(char symbol) const
{
    if (symbol == player1Symbol)
        return score1;

    return score2;
}
bool SUS_Game::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    if (symbol != player1Symbol && symbol != player2Symbol)
        return false;

    int oldCount = count_SUS();

    board[x][y] = symbol;
    n_moves++;

    update_score(symbol, count_SUS() - oldCount);

    return true;
}
bool SUS_Game::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != move.get_symbol())
        return false;

    // take back the points that this move created
    int oldCount = count_SUS();
    board[x][y] = BLANK;
    n_moves--;
    update_score(move.get_symbol(), count_SUS() - oldCount);

    return true;
}

//check for winning
int SUS_Game::count_SUS() const
{
    int count = 0;

    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] == 'S' &&
            board[i][1] == 'U' &&
            board[i][2] == 'S')
        {
            count++;
        }
    }

    for (int j = 0; j < 3; j++)
    {
        if (board[0][j] == 'S' &&
            board[1][j] == 'U' &&
            board[2][j] == 'S')
        {
            count++;
        }
    }

    if (board[0][0] == 'S' &&
        board[1][1] == 'U' &&
        board[2][2] == 'S')
    {
        count++;
    }

    if (board[0][2] == 'S' &&
        board[1][1] == 'U' &&
        board[2][0] == 'S')
    {
        count++;
    }

    return count;
}
void SUS_Game::update_score(char symbol, int delta)
{
    if (symbol == player1Symbol)
        score1 += delta;
    else
        score2 += delta;
}

bool SUS_Game::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 9 && score1 == score2;
}

bool SUS_Game::is_win(const bgf::Player<char>& player) const
{
    if (n_moves != 9)
        return false;

    if (player.get_symbol() == player1Symbol)
        return score1 > score2;

    return score2 > score1;
}

bool SUS_Game::is_lose(const bgf::Player<char>& player) const
{
    if (n_moves != 9)
        return false;

    if (player.get_symbol() == player1Symbol)
        return score1 < score2;

    return score2 < score1;
}
// for AI
std::unique_ptr<bgf::Board<char>> SUS_Game::clone() const
{
    return std::make_unique<SUS_Game>(*this);
}
vector<bgf::Move<char>> SUS_Game::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == BLANK)
                moves.push_back(bgf::Move<char>(i, j, symbol));
        }
    }

    return moves;
}
// ==================== Smart AI (minimax) ====================

SUSSmartAIPlayer::SUSSmartAIPlayer(string name, char symbol)
    : Player<char>(name, symbol, bgf::PlayerType::AI),
      opponent_symbol(symbol == 'S' ? 'U' : 'S')
{
}

// Minimax with alpha-beta pruning. Works on one board and uses
// update_board / undo_move, so no copies are made while searching.
int SUSSmartAIPlayer::minimax(SUS_Game& game, char turn, int alpha, int beta)
{
    vector<bgf::Move<char>> moves = game.get_valid_moves(turn);

    // board is full: result = my score - opponent score
    if (moves.empty())
        return game.get_score(symbol) - game.get_score(opponent_symbol);

    bool maximizing = (turn == symbol);
    char next = maximizing ? opponent_symbol : symbol;
    int best = maximizing ? numeric_limits<int>::min()
                          : numeric_limits<int>::max();

    for (const auto& move : moves)
    {
        game.update_board(move);
        int value = minimax(game, next, alpha, beta);
        game.undo_move(move);

        if (maximizing) {
            best = max(best, value);
            alpha = max(alpha, best);
        } else {
            best = min(best, value);
            beta = min(beta, best);
        }
        if (beta <= alpha)
            break;
    }
    return best;
}

std::optional<bgf::Move<char>> SUSSmartAIPlayer::choose_move()
{
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board)
        return std::nullopt;

    // work on a clone so the real game is never touched
    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    SUS_Game* game = dynamic_cast<SUS_Game*>(cloned.get());
    if (!game)
        return std::nullopt;

    vector<bgf::Move<char>> moves = game->get_valid_moves(symbol);
    if (moves.empty())
        return std::nullopt;

    int bestScore = numeric_limits<int>::min();
    int bestGain = numeric_limits<int>::min();
    bgf::Move<char> bestMove = moves[0];
    int before = game->get_score(symbol) - game->get_score(opponent_symbol);

    for (const auto& move : moves)
    {
        game->update_board(move);
        // points this move gives right now
        int gain = game->get_score(symbol) - game->get_score(opponent_symbol) - before;
        int score = minimax(*game, opponent_symbol,
                            numeric_limits<int>::min(),
                            numeric_limits<int>::max());
        game->undo_move(move);

        // best final result first; if equal, prefer the move that scores now
        if (score > bestScore || (score == bestScore && gain > bestGain))
        {
            bestScore = score;
            bestGain = gain;
            bestMove = move;
        }
    }
    return bestMove;
}
// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players() {

    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {

            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

            case bgf::PlayerType::AI:
                return std::make_shared<SUSSmartAIPlayer>(name, symbol);

            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(
                    name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", 'S'),
        create_player("Player 2", 'U')
    };
}

std::optional<bgf::Move<char>>
SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {

    int x, y;

    std::cout << "\n" << player.get_name()
              << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) ||
           x < 0 || x > 2 || y < 0 || y > 2) {

        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n');

        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
           }

    return bgf::Move<char>(x, y, player.get_symbol());
}