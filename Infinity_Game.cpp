#include "Infinity_Game.h"
#include <iostream>
#include <limits>

using namespace std;

InfinityBoard::InfinityBoard(char blank_char)
    : bgf::Board<char>(3, 3, blank_char), blank(blank_char) {
}

bool InfinityBoard::check_three_in_line(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) {
            return true;
        }
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym) {
            return true;
        }
    }
    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) {
        return true;
    }
    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) {
        return true;
    }
    return false;
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(r, c)) {
        return false;
    }
    if (board[r][c] != blank) {
        return false;
    }

    board[r][c] = sym;
    move_order.push_back({r, c});
    ++n_moves;

    if (check_three_in_line(sym)) {
        return true;
    }

    if (n_moves >= 7 && !move_order.empty()) {
        pair<int, int> oldest = move_order.front();
        move_order.pop_front();
        if (in_bounds(oldest.first, oldest.second)) {
            board[oldest.first][oldest.second] = blank;
        }
    }

    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return check_three_in_line(player.get_symbol());
}

bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> valid;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == blank) {
                valid.emplace_back(r, c, symbol);
            }
        }
    }
    return valid;
}

InfinityUI::InfinityUI() : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> InfinityUI::setup_players() {
    array<char, 2> symbols = {'X', 'O'};
    array<string, 2> labels = {"Player 1 (X)", "Player 2 (O)"};
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        } else {
            players[i] = make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

optional<bgf::Move<char>> InfinityUI::get_human_move(const bgf::Player<char>& player) {
    int r = -1;
    int c = -1;
    cout << player.get_name() << " (" << player.get_symbol() << ") enter row and col (0 to 2): ";
    if (!(cin >> r >> c)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}

void play_infinity() {
    auto board = make_shared<InfinityBoard>('.');
    auto ui = make_shared<InfinityUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}
