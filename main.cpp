#include "BoardGame_Framework.h"
#include "Numerical_Tic-Tac-Toe.h"
#include "MemoryBoard.h"
#include "_5x5_Tic_Tac_Toe.h"
#include "wordTic_Tac_toe.h"
#include <iostream>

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

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Numerical Tic-Tac-Toe (3x3)\n"
            << "2. Memory Tic-Tac-Toe (3x3)\n"
            << "3. 5 x 5 Tic-Tac-Toe \n"
            << "4. Word Tic-Tac-Toe (3x3)\n"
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
            play_numerical_tic_tac_toe();
            break;
        case 2:
            play_memory();
            break;
        case 3:
            play_5x5_tic_tac_toe();
            break;
        case 4 :
            play_word_tic_tac_toe();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}