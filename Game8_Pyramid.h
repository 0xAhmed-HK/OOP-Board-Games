#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

class PyramidBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    bool is_valid_cell(int row, int col) const;
    bool has_three(char symbol) const;

public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidAIPlayer : public bgf::Player<char> {
private:
    std::mt19937 rng{ std::random_device{}() };
    char opponent_symbol() const;
public:
    PyramidAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
