#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

class Sliding4Board : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    bool has_three(char symbol) const;

public:
    Sliding4Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class Sliding4AIPlayer : public bgf::Player<char> {
private:
    std::mt19937 rng{ std::random_device{}() };
    char opponent_symbol() const;
public:
    Sliding4AIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class Sliding4ConsoleUI : public bgf::ConsoleUI<char> {
public:
    Sliding4ConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
