#include "Numerical_Tic-Tac-Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

vector<int> NumericalConsoleUI::currentNumsEven = {2, 4, 6, 8};
vector<int> NumericalConsoleUI::currentNumsOdd  = {1, 3, 5, 7, 9};

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3,BLANK) { }

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) { return false; }
    if (usedNumbers[sym]==true) {cout<<"This number is already used\n" ; return false;}

    board[x][y] = sym;
    usedNumbers[sym]=true;
    NumericalConsoleUI::currentNumsEven.erase(remove(NumericalConsoleUI::currentNumsEven.begin(),
        NumericalConsoleUI::currentNumsEven.end(), sym), NumericalConsoleUI::currentNumsEven.end());
    NumericalConsoleUI::currentNumsOdd.erase(remove(NumericalConsoleUI::currentNumsOdd.begin(), NumericalConsoleUI::currentNumsOdd.end(), sym), NumericalConsoleUI::currentNumsOdd.end());

    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {

    for (int i = 0; i < 3; ++i) {

        if (board[i][0] != 0 && board[i][1] != 0 &&
            board[i][2] != 0 &&
            board[i][0] + board[i][1] + board[i][2] == 15)
            return true;

        if (board[0][i] != 0 && board[1][i] != 0 &&
            board[2][i] != 0 &&
            board[0][i] + board[1][i] + board[2][i] == 15)
            return true;
    }

    if (board[0][0] != 0 && board[1][1] != 0 &&
        board[2][2] != 0 &&
        board[0][0] + board[1][1] + board[2][2] == 15)
        return true;

    if (board[0][2] != 0 && board[1][1] != 0 &&
        board[2][0] != 0 &&
        board[0][2] + board[1][1] + board[2][0] == 15)
        return true;

    return false;
}


bool NumericalBoard::is_draw(const bgf::Player<int>& player) const { return n_moves == 9 && !is_win(player);}

vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    vector<bgf::Move<int>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {

                for (int num = 1; num <= 9; ++num) {
                    if (usedNumbers[num])
                        continue;

                    if (symbol == 0 && num % 2 == 0)
                        moves.emplace_back(i, j, num);

                    else if (symbol == 1 && num % 2 != 0)
                        moves.emplace_back(i, j, num);
                }
            }
        }
    }

    return moves;
}

//=========================NumericalConsoleUI=======================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y;
    int chosenNum;
    cout << "\n" << player.get_name() << " (" << ((player.get_symbol()==0)? "EVEN": "ODD")
        << "), enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }
    cout << "Enter number to play ";
    if ( player.get_symbol()==EVEN) {
        cout<<"Choose an even number from ";
        for (int i = 0; i < currentNumsEven.size(); i++) {
            if (i==0) {
                cout<<"(";
            }
            cout<<currentNumsEven[i];
            if (i!=currentNumsEven.size()-1) {
                cout<<" , ";
            }
            else {
                cout<<")\n";
            }
        }
    }
    else if ( player.get_symbol()==ODD) {
        cout<<"Choose an odd number from ";
        for (int i = 0; i < currentNumsOdd.size(); i++) {
            if (i==0) {
                cout<<"(";
            }
            cout<<currentNumsOdd[i]<<' ';
            if (i!=currentNumsOdd.size()-1) {
                cout<<" , ";
            }
            else {
                cout<<")\n";
            }
        }
    }

    while (!(cin >> chosenNum) || chosenNum < 1 || chosenNum > 9||
        player.get_symbol()==ODD&& chosenNum % 2==0 ||
        player.get_symbol()==EVEN && chosenNum % 2!=0 ) {

        cin.clear();
        cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        cout << "Invalid input. Please enter number : \n"
                "  from (2,4,6,8) -> Even player\n"
                " or\n "
                "  from (1,3,5,7,9) -> Odd player\n";
    }

    return bgf::Move<int>(x, y, chosenNum);
}

array<shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        while (true) {
            bgf::PlayerType type = prompt_player_type(label);

            switch (type) {
                case bgf::PlayerType::RANDOM:
                    return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
                case bgf::PlayerType::AI:
                    cout<<"Smart AI is not supported in this game\n";
                    break;
                case bgf::PlayerType::HUMAN:
                default:
                    return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
            }
        }
    };

    return {
        create_player("Player ODD", ODD),
        create_player("Player EVEN", EVEN)
   };
}

void NumericalConsoleUI::display_board_matrix( const vector<vector<int>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return ;

    int rows = matrix.size();
    int cols = matrix[0].size();

    cout << "\n    ";
    for (int j = 0; j < cols; ++j)
        cout << setw(cell_width + 1) << j;

    cout << "\n   " << string((cell_width + 2) * cols, '-') << "\n";

    for (int i = 0; i < rows; ++i) {
        cout << setw(2) << i << " |";

        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] == 0)
                cout << setw(cell_width) << " ";
            else
                cout << setw(cell_width) << matrix[i][j];

            cout << " |";
        }

        cout << "\n   " << string((cell_width + 2) * cols, '-') << "\n";
    }

    cout << endl;
}





