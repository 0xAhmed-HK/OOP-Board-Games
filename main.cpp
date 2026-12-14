#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Numerical_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"

#include <memory>
#include <limits>
#include <iostream>

// Classic XO Game
void play_xo()
{
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Numerical Tic-Tac-Toe Game
void play_numerical()
{
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

// SUS Game
void play_sus()
{
    auto ui = std::make_shared<SUSConsoleUI>();
    auto players = ui->setup_players();

    auto board = std::make_shared<SUSBoard>(
        players[0]->get_symbol(),
        players[1]->get_symbol());

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Four-in-a-Row Game
void play_four_in_a_row()
{
    auto ui = std::make_shared<FourUI>();
    auto board = std::make_shared<FourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Memory Tic-Tac-Toe Game
void play_memory()
{
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
int main()
{
    while (true)
    {
        std::cout << "\n====================================\n"
                  << "      FCAI Board Games Menu\n"
                  << "====================================\n"
                  << "1. Classic X-O (3x3)\n"
                  << "2. Numerical Tic-Tac-Toe\n"
                  << "3. Infinity Tic-Tac-Toe\n"
                  << "4. SUS Game\n"
                  << "5. Four-in-a-Row\n"
                  << "6. Memory Tic-Tac-Toe\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice;

        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0)
            break;

        switch (choice)
        {
        case 1:
            play_xo();
            break;

        case 2:
            play_numerical();
            break;

        case 3:
            play_infinity();
            break;

        case 4:
            play_sus();
            break;

        case 5:
            play_four_in_a_row();
            break;

        case 6:
            play_memory();
            break;

        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}