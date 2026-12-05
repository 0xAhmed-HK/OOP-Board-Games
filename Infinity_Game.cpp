#include "Infinity_Game.h"
#include <iostream>
#include <cstdlib>

namespace bgf {

InfinityBoard::InfinityBoard() : Board<char>(3, 3) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            board[r][c] = blank_symbol;
        }
    }
}

void InfinityBoard::remove_oldest_move() {
    if (!move_history.empty()) {
        auto oldest = move_history.front();
        move_history.pop_front();
        board[oldest.first][oldest.second] = blank_symbol;
    }
}

bool InfinityBoard::three_in_a_row(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) return true;
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym) return true;
    }
    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) return true;
    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) return true;
    return false;
}

bool InfinityBoard::update_board(Move<char>* move) {
    if (!move) return false;
    int r = move->get_x();
    int c = move->get_y();
    char sym = move->get_symbol();

    if (r < 0 || r >= rows || c < 0 || c >= columns) return false;
    if (board[r][c] != blank_symbol) return false;

    if (n_moves >= 6) {
        remove_oldest_move();
    }

    board[r][c] = sym;
    move_history.push_back({r, c});
    n_moves++;
    return true;
}

bool InfinityBoard::is_win(Player<char>* player) {
    if (!player) return false;
    return three_in_a_row(player->get_symbol());
}

bool InfinityBoard::is_lose(Player<char>* player) {
    return false;
}

bool InfinityBoard::is_draw(Player<char>* player) {
    return false;
}

bool InfinityBoard::game_is_over(Player<char>* player) {
    return is_win(player);
}

InfinityUI::InfinityUI() : ConsoleUI<char>("Infinity Tic-Tac-Toe", 3) {}

Move<char>* InfinityUI::get_move(Player<char>* player) {
    int r = 0, c = 0;
    if (player->get_type() == PlayerType::HUMAN) {
        std::cout << player->get_name() << " (" << player->get_symbol()
                  << ") - Enter row and col (0-2): ";
        std::cin >> r >> c;
    } else {
        r = std::rand() % 3;
        c = std::rand() % 3;
    }
    return new Move<char>(r, c, player->get_symbol());
}

} 
