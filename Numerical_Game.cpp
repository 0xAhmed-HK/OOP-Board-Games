#include "Numerical_Game.h"
#include <iostream>
#include <limits>

// Constructor
NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, 0)
{
}

// Check if a number was already used
bool NumericalBoard::is_number_used(int number) const
{
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < columns; j++)
        {
            if (board[i][j] == number)
                return true;
        }
    }

    return false;
}

// Update the board
bool NumericalBoard::update_board(const bgf::Move<int> &move)
{
    int row = move.get_x();
    int col = move.get_y();
    int number = move.get_symbol();

    if (!in_bounds(row, col))
        return false;

    if (board[row][col] != 0)
        return false;

    if (number < 1 || number > 9)
        return false;

    if (is_number_used(number))
        return false;

    // First player uses odd numbers
    // Second player uses even numbers
    if (n_moves % 2 == 0 && number % 2 == 0)
        return false;

    if (n_moves % 2 == 1 && number % 2 != 0)
        return false;

    board[row][col] = number;
    n_moves++;

    return true;
}

// Check winning combinations
bool NumericalBoard::has_winning_sum() const
{
    // Rows
    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] != 0 &&
            board[i][1] != 0 &&
            board[i][2] != 0 &&
            board[i][0] + board[i][1] + board[i][2] == 15)
            return true;
    }

    // Columns
    for (int j = 0; j < 3; j++)
    {
        if (board[0][j] != 0 &&
            board[1][j] != 0 &&
            board[2][j] != 0 &&
            board[0][j] + board[1][j] + board[2][j] == 15)
            return true;
    }

    // Main diagonal
    if (board[0][0] != 0 &&
        board[1][1] != 0 &&
        board[2][2] != 0 &&
        board[0][0] + board[1][1] + board[2][2] == 15)
        return true;

    // Other diagonal
    if (board[0][2] != 0 &&
        board[1][1] != 0 &&
        board[2][0] != 0 &&
        board[0][2] + board[1][1] + board[2][0] == 15)
        return true;

    return false;
}

// Check if player wins
bool NumericalBoard::is_win(const bgf::Player<int> &player) const
{
    return has_winning_sum();
}

// Check draw
bool NumericalBoard::is_draw(const bgf::Player<int> &player) const
{
    return n_moves == 9 && !has_winning_sum();
}

// Generate valid moves
std::vector<bgf::Move<int>>
NumericalBoard::get_valid_moves(int symbol) const
{
    std::vector<bgf::Move<int>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] != 0)
                continue;

            for (int number = 1; number <= 9; number++)
            {
                if (is_number_used(number))
                    continue;

                if (symbol == 1 && number % 2 == 1)
                    moves.push_back(bgf::Move<int>(i, j, number));

                if (symbol == 2 && number % 2 == 0)
                    moves.push_back(bgf::Move<int>(i, j, number));
            }
        }
    }

    return moves;
}

// Console UI constructor
NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3)
{
}

// Setup players
std::array<std::shared_ptr<bgf::Player<int>>, 2>
NumericalConsoleUI::setup_players()
{
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;

    for (int i = 0; i < 2; i++)
    {
        std::string name = prompt_player_name(
            i == 0 ? "Player 1" : "Player 2");

        bgf::PlayerType type = prompt_player_type(
            i == 0 ? "Player 1" : "Player 2");

        while (type == bgf::PlayerType::AI)
        {
            std::cout << "Smart AI is not available for this game.\n";

            type = prompt_player_type(
                i == 0 ? "Player 1" : "Player 2");
        }

        if (type == bgf::PlayerType::RANDOM)
        {
            players[i] = std::make_shared<bgf::RandomPlayer<int>>(
                name,
                i == 0 ? 1 : 2);
        }
        else
        {
            players[i] = std::make_shared<bgf::Player<int>>(
                name,
                i == 0 ? 1 : 2,
                bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

// Get human move
std::optional<bgf::Move<int>>
NumericalConsoleUI::get_human_move(
    const bgf::Player<int> &player)
{
    int row, col, number;

    std::cout << "\n"
              << player.get_name() << "'s turn.\n";

    if (player.get_symbol() == 1)
        std::cout << "Available numbers: 1, 3, 5, 7, 9\n";
    else
        std::cout << "Available numbers: 2, 4, 6, 8\n";

    std::cout << "Enter row (0-2), column (0-2), and number: ";

    if (!(std::cin >> row >> col >> number))
    {
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n');

        std::cout << "Invalid input. Try again.\n";
        return std::nullopt;
    }

    return bgf::Move<int>(row, col, number);
}