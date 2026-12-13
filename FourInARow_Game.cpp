#include "FourInARow_Game.h"
#include <iostream>
#include <algorithm>

using namespace std;

// ========== Board ==========

FourBoard::FourBoard() : bgf::Board<char>(6, 7, ' ') {}

bool FourBoard::update_board(const bgf::Move<char> &move)
{
    int col = move.get_x();
    char symbol = move.get_symbol();

    if (col < 0 || col >= 7 || board[0][col] != ' ')
        return false;

    if (symbol != (n_moves % 2 == 0 ? 'X' : 'O'))
        return false;

    for (int r = 5; r >= 0; r--)
    {
        if (board[r][col] == ' ')
        {
            board[r][col] = symbol;
            n_moves++;
            return true;
        }
    }

    return false;
}

bool FourBoard::undo_move(const bgf::Move<char> &move)
{
    int col = move.get_x();

    if (col < 0 || col >= 7 || n_moves == 0)
        return false;

    for (int r = 0; r < 6; r++)
    {
        if (board[r][col] != ' ')
        {
            board[r][col] = ' ';
            n_moves--;
            return true;
        }
    }

    return false;
}

bool FourBoard::has_four(char s) const
{
    int dr[] = {0, 1, 1, 1};
    int dc[] = {1, 0, 1, -1};

    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 7; c++)
            for (int d = 0; d < 4; d++)
            {
                bool found = true;

                for (int k = 0; k < 4; k++)
                {
                    int nr = r + k * dr[d];
                    int nc = c + k * dc[d];

                    if (nr < 0 || nr >= 6 || nc < 0 || nc >= 7 ||
                        board[nr][nc] != s)
                    {
                        found = false;
                        break;
                    }
                }

                if (found)
                    return true;
            }

    return false;
}

bool FourBoard::is_win(const bgf::Player<char> &p) const
{
    return has_four(p.get_symbol());
}

bool FourBoard::is_draw(const bgf::Player<char> &) const
{
    return n_moves == 42 && !has_four('X') && !has_four('O');
}

unique_ptr<bgf::Board<char>> FourBoard::clone() const
{
    return make_unique<FourBoard>(*this);
}

vector<bgf::Move<char>> FourBoard::get_valid_moves(char s) const
{
    vector<bgf::Move<char>> moves;

    if (s != (n_moves % 2 == 0 ? 'X' : 'O'))
        return moves;

    for (int c = 0; c < 7; c++)
        if (board[0][c] == ' ')
            moves.emplace_back(c, 0, s);

    return moves;
}

// تقييم وضع اللوحة للـAI
int FourBoard::evaluate(char s) const
{
    char opponent = (s == 'X') ? 'O' : 'X';
    int score = 0;

    int dr[] = {0, 1, 1, 1};
    int dc[] = {1, 0, 1, -1};

    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 7; c++)
            for (int d = 0; d < 4; d++)
            {
                int mine = 0, other = 0, empty = 0;

                for (int k = 0; k < 4; k++)
                {
                    int nr = r + k * dr[d];
                    int nc = c + k * dc[d];

                    if (nr < 0 || nr >= 6 || nc < 0 || nc >= 7)
                    {
                        empty = -10;
                        break;
                    }

                    if (board[nr][nc] == s)
                        mine++;
                    else if (board[nr][nc] == opponent)
                        other++;
                    else
                        empty++;
                }

                if (empty < 0)
                    continue;

                if (mine == 3 && empty == 1)
                    score += 10;
                if (mine == 2 && empty == 2)
                    score += 3;
                if (other == 3 && empty == 1)
                    score -= 10;
                if (other == 2 && empty == 2)
                    score -= 3;
            }

    return score;
}

// ========== Smart AI ==========

FourAI::FourAI(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int FourAI::minimax(FourBoard &b, int depth, int alpha, int beta) const
{
    char opponent = (symbol == 'X') ? 'O' : 'X';

    if (b.has_four(symbol))
        return 100000;
    if (b.has_four(opponent))
        return -100000;
    if (depth == 0 || b.get_n_moves() == 42)
        return b.evaluate(symbol);

    char current = (b.get_n_moves() % 2 == 0) ? 'X' : 'O';
    bool maximizing = (current == symbol);

    int best = maximizing ? -1000000 : 1000000;

    for (auto move : b.get_valid_moves(current))
    {
        b.update_board(move);

        int value = minimax(b, depth - 1, alpha, beta);

        b.undo_move(move);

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

optional<bgf::Move<char>> FourAI::choose_move()
{
    auto original = dynamic_cast<const FourBoard *>(boardPtr);
    if (!original)
        return nullopt;

    auto copy = original->clone();
    auto b = dynamic_cast<FourBoard *>(copy.get());

    int best = -1000000;
    optional<bgf::Move<char>> result;

    for (auto move : b->get_valid_moves(symbol))
    {
        b->update_board(move);

        int value = minimax(*b, 4, -1000000, 1000000);

        b->undo_move(move);

        if (value > best)
        {
            best = value;
            result = move;
        }
    }

    return result;
}

// ========== UI ==========

FourUI::FourUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> FourUI::setup_players()
{
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; i++)
    {
        string name = prompt_player_name("Player " + to_string(i + 1));
        auto type = prompt_player_type("Player " + to_string(i + 1));

        char s = (i == 0) ? 'X' : 'O';

        if (type == bgf::PlayerType::RANDOM)
            players[i] = make_shared<bgf::RandomPlayer<char>>(name, s);

        else if (type == bgf::PlayerType::AI)
            players[i] = make_shared<FourAI>(name, s);

        else
            players[i] = make_shared<bgf::Player<char>>(
                name, s, bgf::PlayerType::HUMAN);
    }

    return players;
}

optional<bgf::Move<char>>
FourUI::get_human_move(const bgf::Player<char> &p)
{
    int col;

    cout << p.get_name() << " (" << p.get_symbol()
         << "), choose column (1-7): ";

    cin >> col;

    return bgf::Move<char>(col - 1, 0, p.get_symbol());
}