#include "SUS_Game.h"
#include <iostream>
#include <cctype>
#include <algorithm>

using namespace std;

// ================= SUS Board =================

SUSBoard::SUSBoard(char p1, char p2)
    : bgf::Board<char>(3, 3, ' ')
{
    symbols[0] = toupper(p1);
    symbols[1] = toupper(p2);
}

int SUSBoard::count_sus(int x, int y) const
{
    const int lines[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}};

    int points = 0;

    for (int i = 0; i < 8; i++)
    {
        bool contains_move = false;

        for (int j = 0; j < 3; j++)
        {
            int r = lines[i][j][0];
            int c = lines[i][j][1];

            if (r == x && c == y)
                contains_move = true;
        }

        if (contains_move &&
            board[lines[i][0][0]][lines[i][0][1]] == 'S' &&
            board[lines[i][1][0]][lines[i][1][1]] == 'U' &&
            board[lines[i][2][0]][lines[i][2][1]] == 'S')
        {
            points++;
        }
    }

    return points;
}

bool SUSBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = toupper(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != ' ')
        return false;

    int current = n_moves % 2;

    if (symbol != symbols[current])
        return false;

    board[x][y] = symbol;

    int points = count_sus(x, y);

    scores[current] += points;
    move_points.push_back(points);
    n_moves++;

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == ' ' || n_moves == 0)
        return false;

    int previous = (n_moves - 1) % 2;

    scores[previous] -= move_points.back();
    move_points.pop_back();

    board[x][y] = ' ';
    n_moves--;

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char> &player) const
{
    if (n_moves != 9)
        return false;

    int index = (player.get_symbol() == symbols[0]) ? 0 : 1;

    return scores[index] > scores[1 - index];
}

bool SUSBoard::is_lose(const bgf::Player<char> &player) const
{
    if (n_moves != 9)
        return false;

    int index = (player.get_symbol() == symbols[0]) ? 0 : 1;

    return scores[index] < scores[1 - index];
}

bool SUSBoard::is_draw(const bgf::Player<char> &) const
{
    return n_moves == 9 && scores[0] == scores[1];
}

unique_ptr<bgf::Board<char>> SUSBoard::clone() const
{
    return make_unique<SUSBoard>(*this);
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;

    if (toupper(symbol) != symbols[n_moves % 2])
        return moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
                moves.emplace_back(i, j, symbol);
        }
    }

    return moves;
}

int SUSBoard::get_score(int index) const
{
    return scores[index];
}

char SUSBoard::get_player_symbol(int index) const
{
    return symbols[index];
}

// ================= Minimax AI =================

SUSMinimaxPlayer::SUSMinimaxPlayer(string name, char symbol, int index)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
      player_index(index)
{
}

int SUSMinimaxPlayer::minimax(SUSBoard &board, int alpha, int beta) const
{
    if (board.get_n_moves() == 9)
        return board.get_score(player_index) -
               board.get_score(1 - player_index);

    int current = board.get_n_moves() % 2;
    char symbol = board.get_player_symbol(current);

    bool maximizing = (current == player_index);

    int best = maximizing ? -100 : 100;

    for (const auto &move : board.get_valid_moves(symbol))
    {
        board.update_board(move);

        int value = minimax(board, alpha, beta);

        board.undo_move(move);

        if (maximizing)
        {
            best = max(best, value);
            alpha = max(alpha, best);
        }
        else
        {
            best = min(best, value);
            beta = min(beta, best);
        }

        if (beta <= alpha)
            break;
    }

    return best;
}

optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move()
{
    auto *original = dynamic_cast<const SUSBoard *>(boardPtr);

    if (!original)
        return nullopt;

    auto copy = original->clone();
    auto *board = dynamic_cast<SUSBoard *>(copy.get());

    if (!board)
        return nullopt;

    auto moves = board->get_valid_moves(symbol);

    int best_value = -100;
    optional<bgf::Move<char>> best_move;

    for (const auto &move : moves)
    {
        board->update_board(move);

        int value = minimax(*board, -100, 100);

        board->undo_move(move);

        if (value > best_value)
        {
            best_value = value;
            best_move = move;
        }
    }

    return best_move;
}

// ================= SUS Console UI =================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

array<shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players()
{
    array<shared_ptr<bgf::Player<char>>, 2> players;

    string names[2];
    bgf::PlayerType types[2];

    names[0] = prompt_player_name("Player 1");
    types[0] = prompt_player_type("Player 1");

    char symbol;

    cout << "Choose your symbol (S/U): ";
    cin >> symbol;
    symbol = toupper(symbol);

    while (symbol != 'S' && symbol != 'U')
    {
        cout << "Choose S or U: ";
        cin >> symbol;
        symbol = toupper(symbol);
    }

    names[1] = prompt_player_name("Player 2");
    types[1] = prompt_player_type("Player 2");

    char symbols[2] = {symbol, (symbol == 'S') ? 'U' : 'S'};

    for (int i = 0; i < 2; i++)
    {

        if (types[i] == bgf::PlayerType::RANDOM)
        {
            players[i] = make_shared<bgf::RandomPlayer<char>>(
                names[i], symbols[i]);
        }
        else if (types[i] == bgf::PlayerType::AI)
        {
            players[i] = make_shared<SUSMinimaxPlayer>(
                names[i], symbols[i], i);
        }
        else
        {
            players[i] = make_shared<bgf::Player<char>>(
                names[i], symbols[i], bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

optional<bgf::Move<char>>
SUSConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;

    cout << player.get_name() << " (" << player.get_symbol()
         << "), enter row and column (0-2): ";

    cin >> x >> y;

    return bgf::Move<char>(x, y, player.get_symbol());
}