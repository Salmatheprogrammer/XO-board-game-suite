#include "MemoryBoard.h"


MemoryBoard::MemoryBoard() : bgf::Board<char>(3, 3,BLANK)
{
}
bool MemoryBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (x < 0 || x >= 3 || y < 0 || y >= 3)
        return false;

    if (board[x][y] != BLANK)
        return false;

    board[x][y] = move.get_symbol();

    n_moves++;

    return true;
}
bool MemoryBoard::is_win(const bgf::Player<char>& player) const
{
    char s = player.get_symbol();

    if (board[0][0] == s && board[0][1] == s && board[0][2] == s)
        return true;

    if (board[1][0] == s && board[1][1] == s && board[1][2] == s)
        return true;

    if (board[2][0] == s && board[2][1] == s && board[2][2] == s)
        return true;

    if (board[0][0] == s && board[1][0] == s && board[2][0] == s)
        return true;

    if (board[0][1] == s && board[1][1] == s && board[2][1] == s)
        return true;

    if (board[0][2] == s && board[1][2] == s && board[2][2] == s)
        return true;

    if (board[0][0] == s && board[1][1] == s && board[2][2] == s)
        return true;

    if (board[0][2] == s && board[1][1] == s && board[2][0] == s)
        return true;

    return false;
}
bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const
{
    std::vector<std::vector<char>> display(3, std::vector<char>(3, ' '));

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] != BLANK)
                display[i][j] = '#';
        }
    }

    return display;
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == BLANK)
            {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }

    return moves;
}
bool MemoryBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (x < 0 || x >= 3 || y < 0 || y >= 3)
        return false;

    if (board[x][y] != move.get_symbol())
        return false;

    board[x][y] = BLANK;
    n_moves--;

    return true;
}
MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// ==================== setup_players ====================

array<shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    // A small function that builds ONE player (so we don't repeat code twice)
    auto create_player = [this](const string& label, char symbol)
        -> shared_ptr<bgf::Player<char>> {

        string name = prompt_player_name(label);               // from the base class
        bgf::PlayerType type = prompt_player_type(label);      // from the base class

        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }

        if (type == bgf::PlayerType::AI) {
            display_message("Smart AI is not available in Memory X-O, using Random Computer.");
        }
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    display_message("=== Memory Tic-Tac-Toe: Players Setup ===");

    auto p1 = create_player("Player X", 'X');
    auto p2 = create_player("Player O", 'O');

    return { p1, p2 };
}

// ==================== get_human_move ====================

optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";


    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}