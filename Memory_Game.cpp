#include "Memory_Game.h"

#include <iostream>
#include <limits>
#include <algorithm>

using namespace std;

// ==========================================
// MEMORY BOARD
// ==========================================

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, ' ')
{
}

// Update Board
bool MemoryBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != ' ')
        return false;

    // Enforce correct turn
    char expected = (n_moves % 2 == 0) ? 'X' : 'O';

    if (symbol != expected)
        return false;

    board[x][y] = symbol;

    n_moves++;

    return true;
}

// Check winning line
bool MemoryBoard::has_line(char symbol) const
{
    for (int i = 0; i < 3; i++)
    {
        // Rows
        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol)
            return true;

        // Columns
        if (board[0][i] == symbol &&
            board[1][i] == symbol &&
            board[2][i] == symbol)
            return true;
    }

    // Main diagonal
    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol)
        return true;

    // Secondary diagonal
    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol)
        return true;

    return false;
}

// Check Win
bool MemoryBoard::is_win(
    const bgf::Player<char> &player) const
{
    return has_line(player.get_symbol());
}

// Check Draw
bool MemoryBoard::is_draw(
    const bgf::Player<char> &) const
{
    return n_moves == 9 &&
           !has_line('X') &&
           !has_line('O');
}

// Undo Move
bool MemoryBoard::undo_move(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (n_moves == 0)
        return false;

    if (board[x][y] != move.get_symbol())
        return false;

    char expected = (n_moves % 2 == 0) ? 'O' : 'X';

    if (move.get_symbol() != expected)
        return false;

    board[x][y] = ' ';

    n_moves--;

    return true;
}

// Clone Board
unique_ptr<bgf::Board<char>> MemoryBoard::clone() const
{
    return make_unique<MemoryBoard>(*this);
}

// Get Valid Moves
vector<bgf::Move<char>>
MemoryBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;

    char expected = (n_moves % 2 == 0) ? 'X' : 'O';

    if (symbol != expected)
        return moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

// Hide Board Marks
vector<vector<char>>
MemoryBoard::get_display_matrix() const
{
    return vector<vector<char>>(
        3,
        vector<char>(3, ' '));
}

// ==========================================
// SMART AI - MINIMAX
// ==========================================

MemoryAI::MemoryAI(string name, char symbol)
    : bgf::Player<char>(
          name,
          symbol,
          bgf::PlayerType::AI)
{
}

// Minimax Algorithm
int MemoryAI::minimax(MemoryBoard &b, int depth) const
{
    char opponent = (symbol == 'X') ? 'O' : 'X';

    // AI wins
    if (b.has_line(symbol))
        return 10 - depth;

    // Opponent wins
    if (b.has_line(opponent))
        return depth - 10;

    // Draw
    if (b.get_n_moves() == 9)
        return 0;

    char current =
        (b.get_n_moves() % 2 == 0) ? 'X' : 'O';

    bool maximizing = (current == symbol);

    int best = maximizing ? -1000 : 1000;

    auto moves = b.get_valid_moves(current);

    for (const auto &move : moves)
    {
        b.update_board(move);

        int score = minimax(b, depth + 1);

        b.undo_move(move);

        if (maximizing)
            best = max(best, score);
        else
            best = min(best, score);
    }

    return best;
}

// Choose Best Move
optional<bgf::Move<char>> MemoryAI::choose_move()
{
    auto original =
        dynamic_cast<const MemoryBoard *>(boardPtr);

    if (!original)
        return nullopt;

    auto copy = original->clone();

    auto b = dynamic_cast<MemoryBoard *>(copy.get());

    if (!b)
        return nullopt;

    auto moves = b->get_valid_moves(symbol);

    if (moves.empty())
        return nullopt;

    int bestScore = -1000;

    optional<bgf::Move<char>> bestMove;

    for (const auto &move : moves)
    {
        b->update_board(move);

        int score = minimax(*b, 0);

        b->undo_move(move);

        if (score > bestScore)
        {
            bestScore = score;
            bestMove = move;
        }
    }

    return bestMove;
}

// ==========================================
// MEMORY CONSOLE UI
// ==========================================

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

// Setup Players
array<shared_ptr<bgf::Player<char>>, 2>
MemoryConsoleUI::setup_players()
{
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; i++)
    {
        string name =
            prompt_player_name(
                "Player " + to_string(i + 1));

        auto type =
            prompt_player_type(
                "Player " + to_string(i + 1));

        char symbol = (i == 0) ? 'X' : 'O';

        if (type == bgf::PlayerType::RANDOM)
        {
            players[i] =
                make_shared<bgf::RandomPlayer<char>>(
                    name,
                    symbol);
        }

        else if (type == bgf::PlayerType::AI)
        {
            players[i] =
                make_shared<MemoryAI>(
                    name,
                    symbol);
        }

        else
        {
            players[i] =
                make_shared<bgf::Player<char>>(
                    name,
                    symbol,
                    bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

// Human Move
optional<bgf::Move<char>>
MemoryConsoleUI::get_human_move(
    const bgf::Player<char> &player)
{
    int x, y;

    cout << "\n"
         << player.get_name()
         << " (" << player.get_symbol() << ")"
         << ", enter row and column (0-2): ";

    while (!(cin >> x >> y) ||
           x < 0 || x > 2 ||
           y < 0 || y > 2)
    {
        cin.clear();

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n');

        cout << "Invalid input. Enter row and column (0-2): ";
    }

    return bgf::Move<char>(
        x,
        y,
        player.get_symbol());
}