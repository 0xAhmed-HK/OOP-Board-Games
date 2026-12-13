#ifndef NUMERICAL_GAME_H
#define NUMERICAL_GAME_H

#include "BoardGame_Framework.h"
#include <memory>
#include <array>
#include <optional>

class NumericalBoard : public bgf::Board<int>
{
private:
    bool is_number_used(int number) const;
    bool has_winning_sum() const;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int> &move) override;
    bool is_win(const bgf::Player<int> &player) const override;
    bool is_draw(const bgf::Player<int> &player) const;

    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalAIPlayer : public bgf::Player<int>
{
public:
    NumericalAIPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int>
{
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2>
    setup_players() override;

    std::optional<bgf::Move<int>>
    get_human_move(const bgf::Player<int> &player) override;
};

#endif