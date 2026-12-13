#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace diamond_game {

class DiamondBoard : public bgf::Board<char> {
private:
    char blank_char;
    char blocked_char;

    struct LineInfo {
        int length;
        int direction;
        std::vector<std::pair<int, int>> cells;
    };

    std::vector<LineInfo> collect_lines(char sym) const;

public:
    DiamondBoard();

    static bool is_diamond_cell(int r, int c);

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool game_is_over(const bgf::Player<char>& player) const override;

    bool undo_move(const bgf::Move<char>& move);
    std::unique_ptr<bgf::Board<char>> clone() const;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const;

    void display() const override;
};

class SmartDiamondPlayer : public bgf::Player<char> {
public:
    SmartDiamondPlayer(const std::string& name, char symbol);
    std::optional<bgf::Move<char>> choose_move(const bgf::Board<char>& board) override;
};

class DiamondUI : public bgf::ConsoleUI<char> {
public:
    DiamondUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

} 
