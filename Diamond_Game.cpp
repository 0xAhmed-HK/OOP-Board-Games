#include "Diamond_Game.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

std::vector<DiamondBoard::LineInfo> DiamondBoard::get_lines_for_symbol(char sym) const {
    std::vector<LineInfo> lines;
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (!is_diamond_cell(r, c) || board[r][c] != sym) continue;

            for (int d = 0; d < 4; ++d) {
                int pr = r - dr[d];
                int pc = c - dc[d];
                if (in_bounds(pr, pc) && is_diamond_cell(pr, pc) && board[pr][pc] == sym) {
                    continue;
                }

                int len = 0;
                int cr = r, cc = c;
                while (in_bounds(cr, cc) && is_diamond_cell(cr, cc) && board[cr][cc] == sym) {
                    ++len;
                    cr += dr[d];
                    cc += dc[d];
                }
                if (len >= 3) {
                    lines.push_back({len, d});
                }
            }
        }
    }
    return lines;
}

bool DiamondBoard::is_diamond_cell(int r, int c) {
    return std::abs(r - 2) + std::abs(c - 2) <= 2;
}

DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, EMPTY) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (!is_diamond_cell(r, c)) {
                board[r][c] = BLOCKED;
            }
        }
    }
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !is_diamond_cell(x, y)) return false;
    if (board[x][y] != EMPTY) return false;
    if (sym != 'X' && sym != 'O') return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::has_line_of_len(char sym, int target_len, int forbid_dir) const {
    auto lines = get_lines_for_symbol(sym);
    for (const auto& ln : lines) {
        if (ln.dir != forbid_dir && ln.length >= target_len) {
            return true;
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    auto lines = get_lines_for_symbol(sym);

    for (const auto& l3 : lines) {
        if (l3.length >= 3) {
            for (const auto& l4 : lines) {
                if (l4.length >= 4 && l3.dir != l4.dir) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool DiamondBoard::is_lose(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    auto lines = get_lines_for_symbol(opp);

    for (const auto& l3 : lines) {
        if (l3.length >= 3) {
            for (const auto& l4 : lines) {
                if (l4.length >= 4 && l3.dir != l4.dir) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player) || is_lose(player)) return false;
    return get_valid_moves('X').empty();
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_diamond_cell(r, c) && board[r][c] == EMPTY) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    auto copy = std::make_unique<DiamondBoard>();
    copy->board = this->board;
    copy->n_moves = this->n_moves;
    return copy;
}

int DiamondBoard::evaluate_for(char ai_sym) const {
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    auto ai_lines = get_lines_for_symbol(ai_sym);
    auto opp_lines = get_lines_for_symbol(opp_sym);

    int ai_max3 = 0, ai_max4 = 0;
    for (const auto& ln : ai_lines) {
        if (ln.length >= 3) ai_max3 = std::max(ai_max3, ln.length);
        if (ln.length >= 4) ai_max4 = std::max(ai_max4, ln.length);
    }

    int opp_max3 = 0, opp_max4 = 0;
    for (const auto& ln : opp_lines) {
        if (ln.length >= 3) opp_max3 = std::max(opp_max3, ln.length);
        if (ln.length >= 4) opp_max4 = std::max(opp_max4, ln.length);
    }

    return (ai_max3 * 15 + ai_max4 * 40) - (opp_max3 * 15 + opp_max4 * 40);
}

int DiamondSmartAI::minimax(bgf::Board<char>* cur_board, int depth, int alpha, int beta,
                            bool is_maximizing, char ai_sym, char opp_sym) const {
    bgf::Player<char> ai_ref("AI", ai_sym, bgf::PlayerType::AI);
    ai_ref.set_board_ptr(cur_board);

    if (cur_board->is_win(ai_ref)) return 10000 - depth;
    if (cur_board->is_lose(ai_ref)) return -10000 + depth;
    if (cur_board->is_draw(ai_ref) || depth >= max_depth) {
        auto* d_board = dynamic_cast<DiamondBoard*>(cur_board);
        return d_board ? d_board->evaluate_for(ai_sym) : 0;
    }

    char turn_sym = is_maximizing ? ai_sym : opp_sym;
    auto moves = cur_board->get_valid_moves(turn_sym);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            auto next = cur_board->clone();
            if (!next) break;
            next->update_board(m);
            int score = minimax(next.get(), depth + 1, alpha, beta, false, ai_sym, opp_sym);
            best = std::max(best, score);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            auto next = cur_board->clone();
            if (!next) break;
            next->update_board(m);
            int score = minimax(next.get(), depth + 1, alpha, beta, true, ai_sym, opp_sym);
            best = std::min(best, score);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

DiamondSmartAI::DiamondSmartAI(std::string name, char symbol, int depth)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), max_depth(depth) {}

std::optional<bgf::Move<char>> DiamondSmartAI::choose_move() {
    const bgf::Board<char>* b = this->get_board_ptr();
    if (!b) return std::nullopt;

    auto moves = b->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    char ai_sym = this->symbol;
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves[0];

    for (const auto& m : moves) {
        auto next = b->clone();
        if (!next) continue;
        next->update_board(m);
        int score = minimax(next.get(), 1, std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(), false, ai_sym, opp_sym);
        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    const char syms[2] = {'X', 'O'};
    const std::string labels[2] = {"Player 1 (X)", "Player 2 (O)"};
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType ptype = prompt_player_type(labels[i]);
        if (ptype == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, syms[i]);
        } else if (ptype == bgf::PlayerType::AI) {
            players[i] = std::make_shared<DiamondSmartAI>(name, syms[i], 4);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, syms[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r = 0, c = 0;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter row and col (0-4): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}
