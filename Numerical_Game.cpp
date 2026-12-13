#include "Numerical_Game.h"
#include <iostream>
#include <algorithm>

using namespace std;

// ================= BOARD =================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, 0) {}

bool NumericalBoard::is_number_used(int number) const
{
    for (const auto &row : board)
        for (int cell : row)
            if (cell == number)
                return true;

    return false;
}

bool NumericalBoard::has_winning_sum() const
{
    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] && board[i][1] && board[i][2] &&
            board[i][0] + board[i][1] + board[i][2] == 15)
            return true;

        if (board[0][i] && board[1][i] && board[2][i] &&
            board[0][i] + board[1][i] + board[2][i] == 15)
            return true;
    }

    return (board[0][0] && board[1][1] && board[2][2] &&
            board[0][0] + board[1][1] + board[2][2] == 15) ||

           (board[0][2] && board[1][1] && board[2][0] &&
            board[0][2] + board[1][1] + board[2][0] == 15);
}

bool NumericalBoard::update_board(const bgf::Move<int> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != 0)
        return false;

    if (number < 1 || number > 9 || is_number_used(number))
        return false;

    if ((n_moves % 2 == 0 && number % 2 == 0) ||
        (n_moves % 2 == 1 && number % 2 != 0))
        return false;

    board[x][y] = number;
    n_moves++;

    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int> &player) const
{
    return has_winning_sum();
}

bool NumericalBoard::is_draw(const bgf::Player<int> &player) const
{
    return n_moves == 9 && !has_winning_sum();
}

vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const
{
    vector<bgf::Move<int>> moves;

    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] == 0)
                for (int n = (symbol == 1 ? 1 : 2); n <= 9; n += 2)
                    if (!is_number_used(n))
                        moves.emplace_back(i, j, n);

    return moves;
}

// ================= AI EVALUATION =================

int evaluate(const array<array<int, 3>, 3> &b)
{
    for (int i = 0; i < 3; i++)
    {
        if (b[i][0] && b[i][1] && b[i][2] &&
            b[i][0] + b[i][1] + b[i][2] == 15)
            return 1;

        if (b[0][i] && b[1][i] && b[2][i] &&
            b[0][i] + b[1][i] + b[2][i] == 15)
            return 1;
    }

    if ((b[0][0] && b[1][1] && b[2][2] &&
         b[0][0] + b[1][1] + b[2][2] == 15) ||

        (b[0][2] && b[1][1] && b[2][0] &&
         b[0][2] + b[1][1] + b[2][0] == 15))
        return 1;

    return 0;
}

// ================= MINIMAX =================

int minimax(array<array<int, 3>, 3> &b,
            bool used[],
            int moves,
            int ai,
            int depth,
            int alpha,
            int beta)
{
    if (evaluate(b))
        return ((moves % 2 ? 1 : 2) == ai)
                   ? 10 - depth
                   : depth - 10;

    if (moves == 9)
        return 0;

    bool maximizing = (moves % 2 ? 2 : 1) == ai;

    int best = maximizing ? -100 : 100;
    int symbol = moves % 2 ? 2 : 1;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (b[i][j] != 0)
                continue;

            for (int n = symbol; n <= 9; n += 2)
            {
                if (used[n])
                    continue;

                b[i][j] = n;
                used[n] = true;

                int score = minimax(
                    b, used, moves + 1, ai,
                    depth + 1, alpha, beta);

                b[i][j] = 0;
                used[n] = false;

                if (maximizing)
                {
                    best = max(best, score);
                    alpha = max(alpha, best);
                }
                else
                {
                    best = min(best, score);
                    beta = min(beta, best);
                }

                if (beta <= alpha)
                    return best;
            }
        }
    }

    return best;
}

// ================= AI PLAYER =================

NumericalAIPlayer::NumericalAIPlayer(string name, int symbol)
    : bgf::Player<int>(name, symbol, bgf::PlayerType::AI)
{
}

optional<bgf::Move<int>> NumericalAIPlayer::choose_move()
{
    auto currentBoard =
        dynamic_cast<const NumericalBoard *>(get_board_ptr());

    if (currentBoard == nullptr)
        return nullopt;

    array<array<int, 3>, 3> b{};
    bool used[10] = {};

    const auto &matrix = currentBoard->get_board_matrix();

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            b[i][j] = matrix[i][j];

            if (b[i][j] != 0)
                used[b[i][j]] = true;
        }
    }

    int best = -100;

    int aiSymbol = get_symbol();

    optional<bgf::Move<int>> choice = nullopt;

    auto moves = currentBoard->get_valid_moves(aiSymbol);

    for (const auto &move : moves)
    {
        int x = move.get_x();
        int y = move.get_y();
        int n = move.get_symbol();

        b[x][y] = n;
        used[n] = true;

        int alpha = -100;
        int beta = 100;

        int score = minimax(
            b,
            used,
            currentBoard->get_n_moves() + 1,
            aiSymbol,
            1,
            alpha,
            beta);

        b[x][y] = 0;
        used[n] = false;

        if (score > best)
        {
            best = score;
            choice = move;
        }
    }

    return choice;
}

// ================= USER INTERFACE =================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3)
{
}

array<shared_ptr<bgf::Player<int>>, 2>
NumericalConsoleUI::setup_players()
{
    array<shared_ptr<bgf::Player<int>>, 2> players;

    for (int i = 0; i < 2; i++)
    {
        string name = prompt_player_name(
            i == 0 ? "Player 1" : "Player 2");

        auto type = prompt_player_type(
            i == 0 ? "Player 1" : "Player 2");

        int symbol = (i == 0) ? 1 : 2;

        if (type == bgf::PlayerType::AI)
        {
            players[i] =
                make_shared<NumericalAIPlayer>(name, symbol);
        }
        else if (type == bgf::PlayerType::RANDOM)
        {
            players[i] =
                make_shared<bgf::RandomPlayer<int>>(name, symbol);
        }
        else
        {
            players[i] =
                make_shared<bgf::Player<int>>(
                    name, symbol, bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

optional<bgf::Move<int>>
NumericalConsoleUI::get_human_move(const bgf::Player<int> &player)
{
    int row, col, number;

    cout << "\n"
         << player.get_name()
         << " - Enter your number: ";

    cin >> number;

    cout << "Enter row and column (1-3): ";
    cin >> row >> col;

    return bgf::Move<int>(row - 1, col - 1, number);
}