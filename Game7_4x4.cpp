#include "Game7_4x4.h"
#include <algorithm>
#include <iostream>
#include <limits>

Sliding4Board::Sliding4Board() : bgf::Board<char>(4, 4, BLANK) {
    // The assignment's starting-position diagram: four tokens per player.
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
    n_moves = 8;
}

bool Sliding4Board::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    const int toX = move.get_x();
    const int toY = move.get_y();
    const auto origin = move.get_origin();
    const int fromX = origin->first;
    const int fromY = origin->second;
    const char symbol = move.get_symbol();

    if (!in_bounds(fromX, fromY) || !in_bounds(toX, toY)) return false;
    if (fromX == toX && fromY == toY) return false;
    if (board[fromX][fromY] != symbol || board[toX][toY] != BLANK) return false;

    // Only one square horizontally OR vertically; no diagonal moves or jumping.
    const int distance = std::abs(fromX - toX) + std::abs(fromY - toY);
    if (distance != 1) return false;

    board[fromX][fromY] = BLANK;
    board[toX][toY] = symbol;
    ++n_moves;
    return true;
}

bool Sliding4Board::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    const auto origin = move.get_origin();
    const int fromX = origin->first;
    const int fromY = origin->second;
    const int toX = move.get_x();
    const int toY = move.get_y();
    const char symbol = move.get_symbol();

    if (!in_bounds(fromX, fromY) || !in_bounds(toX, toY)) return false;
    if (board[toX][toY] != symbol || board[fromX][fromY] != BLANK) return false;

    board[toX][toY] = BLANK;
    board[fromX][fromY] = symbol;
    --n_moves;
    return true;
}

bool Sliding4Board::has_three(char symbol) const {
    const int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] != symbol) continue;
            for (const auto& d : directions) {
                const int r2 = r + 2 * d[0];
                const int c2 = c + 2 * d[1];
                if (in_bounds(r2, c2) &&
                    board[r + d[0]][c + d[1]] == symbol &&
                    board[r2][c2] == symbol) return true;
            }
        }
    }
    return false;
}

bool Sliding4Board::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool Sliding4Board::is_draw(const bgf::Player<char>& player) const {
    // A stalemate is treated as a draw if the player to move has no legal slide.
    return get_valid_moves('X').empty() || get_valid_moves('O').empty();
}

std::unique_ptr<bgf::Board<char>> Sliding4Board::clone() const {
    return std::make_unique<Sliding4Board>(*this);
}

std::vector<bgf::Move<char>> Sliding4Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int directions[4][2] = { {-1,0}, {1,0}, {0,-1}, {0,1} };

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] != symbol) continue;
            for (const auto& d : directions) {
                const int nr = r + d[0];
                const int nc = c + d[1];
                if (in_bounds(nr, nc) && board[nr][nc] == BLANK)
                    moves.emplace_back(nr, nc, symbol, r, c);
            }
        }
    }
    return moves;
}

Sliding4AIPlayer::Sliding4AIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char Sliding4AIPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

std::optional<bgf::Move<char>> Sliding4AIPlayer::choose_move() {
    const auto* current = get_board_ptr();
    if (!current) return std::nullopt;
    auto simulation = current->clone();
    if (!simulation) return std::nullopt;

    const auto candidates = simulation->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    std::vector<bgf::Move<char>> safeMoves;

    for (const auto& move : candidates) {
        simulation->update_board(move);
        if (simulation->is_win(me)) return move;

        bool opponentCanWin = false;
        for (const auto& reply : simulation->get_valid_moves(opponent_symbol())) {
            simulation->update_board(reply);
            opponentCanWin = simulation->is_win(opponent);
            simulation->undo_move(reply);
            if (opponentCanWin) break;
        }
        simulation->undo_move(move);
        if (!opponentCanWin) safeMoves.push_back(move);
    }

    const auto& choices = safeMoves.empty() ? candidates : safeMoves;
    std::uniform_int_distribution<std::size_t> pick(0, choices.size() - 1);
    return choices[pick(rng)];
}

Sliding4ConsoleUI::Sliding4ConsoleUI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Sliding4ConsoleUI::setup_players() {
    auto makePlayer = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        const std::string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<Sliding4AIPlayer>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };
    return { makePlayer("Player X", 'X'), makePlayer("Player O", 'O') };
}

std::optional<bgf::Move<char>> Sliding4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fromX, fromY, toX, toY;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter FROM row column then TO row column (0-3): ";
    while (!(std::cin >> fromX >> fromY >> toX >> toY) ||
           fromX < 0 || fromX > 3 || fromY < 0 || fromY > 3 ||
           toX < 0 || toX > 3 || toY < 0 || toY > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter four coordinates from 0 to 3: ";
    }
    return bgf::Move<char>(toX, toY, player.get_symbol(), fromX, fromY);
}
