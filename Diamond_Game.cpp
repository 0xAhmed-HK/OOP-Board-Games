#include "Diamond_Game.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

namespace bgf {

    DiamondBoard::DiamondBoard() : Board<char>(5, 5, BLOCKED) {
        init_diamond_shape();
        init_winning_lines();
    }

    bool DiamondBoard::is_diamond_cell(int r, int c) {
        if (r < 0 || r >= 5 || c < 0 || c >= 5) return false;
        return (std::abs(r - 2) + std::abs(c - 2)) <= 2;
    }

    void DiamondBoard::init_diamond_shape() {
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                board[r][c] = is_diamond_cell(r, c) ? BLANK : BLOCKED;
            }
        }
        n_moves = 0;
    }

    void DiamondBoard::init_winning_lines() {
        lines_of_3.clear();
        lines_of_4.clear();

        const int dr[4] = { 0, 1, 1, 1 };
        const int dc[4] = { 1, 0, 1, -1 };

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                for (int d = 0; d < 4; ++d) {
                    std::vector<std::pair<int, int>> line3;
                    bool ok3 = true;
                    for (int k = 0; k < 3; ++k) {
                        int nr = r + k * dr[d];
                        int nc = c + k * dc[d];
                        if (!is_diamond_cell(nr, nc)) {
                            ok3 = false;
                            break;
                        }
                        line3.emplace_back(nr, nc);
                    }
                    if (ok3) {
                        lines_of_3.push_back(DiamondLine{ d, line3 });
                    }

                    std::vector<std::pair<int, int>> line4;
                    bool ok4 = true;
                    for (int k = 0; k < 4; ++k) {
                        int nr = r + k * dr[d];
                        int nc = c + k * dc[d];
                        if (!is_diamond_cell(nr, nc)) {
                            ok4 = false;
                            break;
                        }
                        line4.emplace_back(nr, nc);
                    }
                    if (ok4) {
                        lines_of_4.push_back(DiamondLine{ d, line4 });
                    }
                }
            }
        }
    }

    bool DiamondBoard::line_all_symbol(const DiamondLine& line, char sym) const {
        for (const auto& cell : line.cells) {
            if (board[cell.first][cell.second] != sym) {
                return false;
            }
        }
        return true;
    }

    bool DiamondBoard::update_board(const Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();
        char sym = move.get_symbol();

        if (!is_diamond_cell(x, y)) return false;
        if (sym != 'X' && sym != 'O') return false;
        if (board[x][y] != BLANK) return false;

        board[x][y] = sym;
        ++n_moves;
        return true;
    }

    bool DiamondBoard::undo_move(const Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();
        if (!is_diamond_cell(x, y)) return false;
        if (board[x][y] == BLANK) return false;

        board[x][y] = BLANK;
        if (n_moves > 0) --n_moves;
        return true;
    }

    bool DiamondBoard::has_win_for_symbol(char sym) const {
        for (const auto& l3 : lines_of_3) {
            if (!line_all_symbol(l3, sym)) continue;
            for (const auto& l4 : lines_of_4) {
                if (l4.dir_id == l3.dir_id) continue;
                if (line_all_symbol(l4, sym)) {
                    return true;
                }
            }
        }
        return false;
    }

    int DiamondBoard::count_completed_lines(char sym, int length) const {
        int count = 0;
        const auto& pool = (length == 3) ? lines_of_3 : lines_of_4;
        for (const auto& line : pool) {
            if (line_all_symbol(line, sym)) {
                ++count;
            }
        }
        return count;
    }

    bool DiamondBoard::is_win(const Player<char>& player) const {
        return has_win_for_symbol(player.get_symbol());
    }

    bool DiamondBoard::is_draw(const Player<char>& player) const {
        if (is_win(player)) return false;
        return n_moves >= 13;
    }

    bool DiamondBoard::game_is_over(const Player<char>& player) const {
        return is_win(player) || is_draw(player);
    }

    std::unique_ptr<Board<char>> DiamondBoard::clone() const {
        auto copy = std::make_unique<DiamondBoard>();
        copy->board = this->board;
        copy->n_moves = this->n_moves;
        return copy;
    }

    std::vector<Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
        std::vector<Move<char>> moves;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                if (is_diamond_cell(r, c) && board[r][c] == BLANK) {
                    moves.emplace_back(r, c, symbol);
                }
            }
        }
        return moves;
    }

    DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol, int depth)
        : Player<char>(std::move(name), symbol, PlayerType::AI), max_depth(depth) {
    }

    char DiamondAIPlayer::opponent_symbol() const {
        return (this->symbol == 'X') ? 'O' : 'X';
    }

    int DiamondAIPlayer::evaluate(const DiamondBoard& b) const {
        const char me = this->symbol;
        const char opp = opponent_symbol();

        if (b.has_win_for_symbol(me)) return 10000;
        if (b.has_win_for_symbol(opp)) return -10000;

        int score = 0;
        score += b.count_completed_lines(me, 3) * 150;
        score += b.count_completed_lines(me, 4) * 300;
        score -= b.count_completed_lines(opp, 3) * 150;
        score -= b.count_completed_lines(opp, 4) * 300;

        if (b.get_cell(2, 2) == me) score += 20;
        else if (b.get_cell(2, 2) == opp) score -= 20;

        return score;
    }

    int DiamondAIPlayer::minimax(DiamondBoard& b, int depth, bool is_max, int alpha, int beta) const {
        const char me = this->symbol;
        const char opp = opponent_symbol();

        if (b.has_win_for_symbol(me)) return 10000 + depth;
        if (b.has_win_for_symbol(opp)) return -10000 - depth;
        if (b.get_n_moves() >= 13 || depth == 0) {
            return evaluate(b);
        }

        const char turn_sym = is_max ? me : opp;
        std::vector<Move<char>> moves = b.get_valid_moves(turn_sym);
        if (moves.empty()) return evaluate(b);

        if (is_max) {
            int best = std::numeric_limits<int>::min();
            for (const auto& m : moves) {
                b.update_board(m);
                int val = minimax(b, depth - 1, false, alpha, beta);
                b.undo_move(m);
                best = std::max(best, val);
                alpha = std::max(alpha, best);
                if (beta <= alpha) break;
            }
            return best;
        }
        else {
            int best = std::numeric_limits<int>::max();
            for (const auto& m : moves) {
                b.update_board(m);
                int val = minimax(b, depth - 1, true, alpha, beta);
                b.undo_move(m);
                best = std::min(best, val);
                beta = std::min(beta, best);
                if (beta <= alpha) break;
            }
            return best;
        }
    }

    std::optional<Move<char>> DiamondAIPlayer::choose_move() {
        const Board<char>* base_ptr = this->get_board_ptr();
        const auto* dboard = dynamic_cast<const DiamondBoard*>(base_ptr);
        if (!dboard) return std::nullopt;

        std::vector<Move<char>> moves = dboard->get_valid_moves(this->symbol);
        if (moves.empty()) return std::nullopt;

        std::unique_ptr<Board<char>> cloned_base = dboard->clone();
        auto* sim_board = dynamic_cast<DiamondBoard*>(cloned_base.get());
        if (!sim_board) return moves.front();

        int best_score = std::numeric_limits<int>::min();
        Move<char> best_move = moves.front();

        for (const auto& m : moves) {
            sim_board->update_board(m);
            int score = minimax(*sim_board, max_depth - 1, false,
                std::numeric_limits<int>::min(),
                std::numeric_limits<int>::max());
            sim_board->undo_move(m);

            if (score > best_score) {
                best_score = score;
                best_move = m;
            }
        }

        return best_move;
    }

    DiamondConsoleUI::DiamondConsoleUI() : ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<Player<char>>, 2> DiamondConsoleUI::setup_players() {
        const char symbols[2] = { 'X', 'O' };
        std::array<std::shared_ptr<Player<char>>, 2> players;

        for (int i = 0; i < 2; ++i) {
            std::string label = "Player " + std::to_string(i + 1) + " (" + symbols[i] + ")";
            std::string name = prompt_player_name(label);
            PlayerType type = prompt_player_type(label);

            if (type == PlayerType::RANDOM) {
                players[i] = std::make_shared<RandomPlayer<char>>(name, symbols[i]);
            }
            else if (type == PlayerType::AI) {
                players[i] = std::make_shared<DiamondAIPlayer>(name, symbols[i], 4);
            }
            else {
                players[i] = std::make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
            }
        }

        return players;
    }

    std::optional<Move<char>> DiamondConsoleUI::get_human_move(const Player<char>& player) {
        int r = -1, c = -1;
        std::cout << player.get_name() << " (" << player.get_symbol()
            << "), enter row and column (0..4): ";
        if (!(std::cin >> r >> c)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return Move<char>(r, c, player.get_symbol());
    }

}
