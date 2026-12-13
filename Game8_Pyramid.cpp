#include "Game8_Pyramid.h"
#include <iostream>
#include <limits>

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, BLANK) {}

bool PyramidBoard::is_valid_cell(int row, int col) const {
    if (!in_bounds(row, col)) return false;
    if (row == 0) return col == 2;
    if (row == 1) return col >= 1 && col <= 3;
    return row == 2;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    const int r = move.get_x();
    const int c = move.get_y();
    if (move.has_origin() || !is_valid_cell(r, c) || board[r][c] != BLANK)
        return false;
    board[r][c] = move.get_symbol();
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    const int r = move.get_x();
    const int c = move.get_y();
    if (!is_valid_cell(r, c) || board[r][c] != move.get_symbol()) return false;
    board[r][c] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::has_three(char s) const {
    // All straight three-cell lines that follow the pyramid's horizontal,
    // vertical, and diagonal directions.
    const int lines[][3][2] = {
        {{1,1},{1,2},{1,3}},
        {{2,0},{2,1},{2,2}}, {{2,1},{2,2},{2,3}}, {{2,2},{2,3},{2,4}},
        {{0,2},{1,1},{2,0}}, {{0,2},{1,2},{2,2}}, {{0,2},{1,3},{2,4}}
    };
    for (const auto& line : lines) {
        if (board[line[0][0]][line[0][1]] == s &&
            board[line[1][0]][line[1][1]] == s &&
            board[line[2][0]][line[2][1]] == s) return true;
    }
    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves >= 9;
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_valid_cell(r, c) && board[r][c] == BLANK)
                moves.emplace_back(r, c, symbol);
        }
    }
    return moves;
}

PyramidAIPlayer::PyramidAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char PyramidAIPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

std::optional<bgf::Move<char>> PyramidAIPlayer::choose_move() {
    const auto* current = get_board_ptr();
    if (!current) return std::nullopt;
    auto simulation = current->clone();
    if (!simulation) return std::nullopt;

    const auto candidates = simulation->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    std::optional<bgf::Move<char>> firstSafe;

    for (const auto& move : candidates) {
        simulation->update_board(move);
        if (simulation->is_win(me)) return move;

        bool blocksOpponent = true;
        for (const auto& reply : simulation->get_valid_moves(opponent_symbol())) {
            simulation->update_board(reply);
            const bool opponentWins = simulation->is_win(opponent);
            simulation->undo_move(reply);
            if (opponentWins) { blocksOpponent = false; break; }
        }
        simulation->undo_move(move);
        if (blocksOpponent && !firstSafe) firstSafe = move;
    }

    if (firstSafe) return firstSafe;
    std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
    return candidates[pick(rng)];
}

PyramidConsoleUI::PyramidConsoleUI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto makePlayer = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        const std::string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<PyramidAIPlayer>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };
    return { makePlayer("Player X", 'X'), makePlayer("Player O", 'O') };
}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& m) const {
    if (m.size() != 3 || m[0].size() != 5) return;
    std::cout << "\n             " << m[0][2] << "\n"
              << "          " << m[1][1] << "   " << m[1][2] << "   " << m[1][3] << "\n"
              << "       " << m[2][0] << "   " << m[2][1] << "   " << m[2][2]
              << "   " << m[2][3] << "   " << m[2][4] << "\n\n"
              << "Coordinates: top (0,2); middle (1,1)-(1,3); bottom (2,0)-(2,4).\n";
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column: ";
    while (!(std::cin >> row >> col) || row < 0 || row > 2 || col < 0 || col > 4 ||
           (row == 0 && col != 2) || (row == 1 && (col < 1 || col > 3))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid pyramid coordinate. Enter a valid row and column: ";
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}
