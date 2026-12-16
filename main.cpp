#include "BoardGame_Framework.h"
#include "Numerical_Tic-Tac-Toe.h"
#include "MemoryBoard.h"
#include "_5x5_Tic_Tac_Toe.h"
#include "wordTic_Tac_toe.h"
#include "SUS_Game.h"
#include "FourInARowBoard.h"
#include "four_by_four.h"
#include "pyramid_xo.h"
#include "Diamond_Tic-Tac-Toe.h"
#include "Misere_Tic-Tac-Toe.h"
#include "infinity_Tic_Tac_Toe.h"
#include <iostream>
#include <limits>
#include <memory>
using namespace std;

void play_misere() {
    auto ui = std::make_shared<misereConsoleUI>();
    auto board = std::make_shared<misereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond_xo() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_infinity_tic_tac_toe() {
    auto ui = std::make_shared<InfinityXOConsoleUI>();
    auto board = std::make_shared<InfinityXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_by_four() {
    auto ui = std::make_shared<FourboardConsoleUI>();
    auto board = std::make_shared<Fourboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid_xo() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_word_tic_tac_toe() {
    auto ui = std::make_shared<WordXOConsoleUI>();
    auto board = std::make_shared<WordXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_5x5_tic_tac_toe() {
    auto ui = std::make_shared<_5x5XOConsoleUI>();
    auto board = std::make_shared<_5x5XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical_tic_tac_toe() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_memory()
{
    auto ui = make_shared<MemoryConsoleUI>();
    auto board = make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();
}
void play_sus() {
    auto ui = make_shared<SUSConsoleUI>();
    auto board = make_shared<SUS_Game>();
    auto players = ui->setup_players();

    board->set_player_symbols(
        players[0]->get_symbol(),
        players[1]->get_symbol()
    );

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    cout << "\nScore: "
         << players[0]->get_name() << " (S) = "
         << board->get_score('S')
         << " | "
         << players[1]->get_name() << " (U) = "
         << board->get_score('U')
         << "\n";
}
void play_four_in_a_row() {
    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
};

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS \n"
            << "2. Four-In-A Row\n"
            << "3. 5 x 5 Tic-Tac-Toe \n"
            << "4. Word Tic-Tac-Toe (3x3)\n"
            << "5. Misere Tic-Tac-Toe (3x3)\n"
            << "6. Diamond Tic-Tac-Toe (7x7)\n"
            << "7. Four by Four (4x4)\n"
            << "8. Pyramid X-O (3x5)\n"
            << "9. Numerical Tic-Tac-Toe (3x3)\n"
            << "10. Memory Tic-Tac-Toe (3x3)\n"
            << "11. Infinity Tic-Tac-Toe (3x3)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_sus();
            break;
        case 2:
            play_four_in_a_row();
            break;
        case 3:
            play_5x5_tic_tac_toe();
            break;
        case 4 :
            play_word_tic_tac_toe();
            break;
        case 5 :
            play_misere();
            break;
        case 6 :
            play_diamond_xo();
           break;
        case 7 :
            play_four_by_four();
            break;
        case 8 :
             play_pyramid_xo();
            break;
        case 9 :
            play_numerical_tic_tac_toe();
            break;
        case 10 :
            play_memory();
            break;
        case 11:
            play_infinity_tic_tac_toe();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}