#include "BoardGame_Framework.h"
#include "Misere_Game.h"
#include <iostream>
#include <limits>

bool MisereBoard::has_three_in_a_row(char sym) const {
    if (sym == blank_char) return false;

    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) return true;
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym) return true;
    }

    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) return true;
    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) return true;

    return false;
}

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, ' ') {}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(r, c)) return false;
    if (board[r][c] != blank_char) return false;
    if (sym != 'X' && sym != 'O') return false;

    board[r][c] = sym;
    ++n_moves;
    return true;
}

bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    return !has_three_in_a_row('X') && !has_three_in_a_row('O') && !is_lose(player);
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    if (!in_bounds(r, c) || board[r][c] == blank_char) return false;

    board[r][c] = blank_char;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == blank_char) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

MisereUI::MisereUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereUI::setup_players() {
    std::string n1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType t1 = prompt_player_type("Player 1 (X)");

    std::string n2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType t2 = prompt_player_type("Player 2 (O)");

    auto make_p = [](const std::string& name, char sym, bgf::PlayerType type) -> std::shared_ptr<bgf::Player<char>> {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        }
        return std::make_shared<bgf::Player<char>>(name, sym, type);
    };

    return { make_p(n1, 'X', t1), make_p(n2, 'O', t2) };
}

std::optional<bgf::Move<char>> MisereUI::get_human_move(const bgf::Player<char>& player) {
    int r = -1, c = -1;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") - enter row and col [0..2]: ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}
