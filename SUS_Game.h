#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char>
{
private:
    char symbols[2];
    int scores[2] = {0, 0};
    std::vector<int> move_points;

    int count_sus(int x, int y) const;

public:
    SUSBoard(char p1 = 'S', char p2 = 'U');

    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(int index) const;
    char get_player_symbol(int index) const;
};

class SUSMinimaxPlayer : public bgf::Player<char>
{
private:
    int player_index;

    int minimax(SUSBoard &board, int alpha, int beta) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol, int index);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char>
{
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
    setup_players() override;

    std::optional<bgf::Move<char>>
    get_human_move(const bgf::Player<char> &player) override;
};