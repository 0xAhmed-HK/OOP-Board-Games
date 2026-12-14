#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>
#include <string>

class MemoryBoard : public bgf::Board<char>
{
public:
    MemoryBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;

    bool undo_move(const bgf::Move<char> &move) override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
    get_valid_moves(char symbol) const override;

    std::vector<std::vector<char>>
    get_display_matrix() const override;

    bool has_line(char symbol) const;
};

// Smart AI
class MemoryAI : public bgf::Player<char>
{
private:
    int minimax(MemoryBoard &board, int depth) const;

public:
    MemoryAI(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// Console UI
class MemoryConsoleUI : public bgf::ConsoleUI<char>
{
public:
    MemoryConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
    setup_players() override;

    std::optional<bgf::Move<char>>
    get_human_move(const bgf::Player<char> &player) override;
};