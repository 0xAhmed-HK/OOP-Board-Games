#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace bgf {

    struct DiamondLine {
        int dir_id;
        std::vector<std::pair<int, int>> cells;
    };

    class DiamondBoard : public Board<char> {
    public:
        static constexpr char BLANK = '.';
        static constexpr char BLOCKED = '#';

    private:
        std::vector<DiamondLine> lines_of_3;
        std::vector<DiamondLine> lines_of_4;

        void init_diamond_shape();
        void init_winning_lines();
        bool line_all_symbol(const DiamondLine& line, char sym) const;

    public:
        DiamondBoard();

        static bool is_diamond_cell(int r, int c);

        bool update_board(const Move<char>& move) override;
        bool undo_move(const Move<char>& move) override;
        bool is_win(const Player<char>& player) const override;
        bool is_draw(const Player<char>& player) const override;
        bool game_is_over(const Player<char>& player) const override;

        std::unique_ptr<Board<char>> clone() const override;
        std::vector<Move<char>> get_valid_moves(char symbol) const override;

        bool has_win_for_symbol(char sym) const;
        int count_completed_lines(char sym, int length) const;
    };

    class DiamondAIPlayer : public Player<char> {
    private:
        int max_depth;

        char opponent_symbol() const;
        int evaluate(const DiamondBoard& b) const;
        int minimax(DiamondBoard& b, int depth, bool is_max, int alpha, int beta) const;

    public:
        DiamondAIPlayer(std::string name, char symbol, int depth = 4);
        std::optional<Move<char>> choose_move() override;
    };

    class DiamondConsoleUI : public ConsoleUI<char> {
    public:
        DiamondConsoleUI();

        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;
        std::optional<Move<char>> get_human_move(const Player<char>& player) override;
    };

}
