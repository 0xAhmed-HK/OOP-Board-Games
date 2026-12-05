#pragma once
#include "BoardGame_Framework.h"
#include <deque>
#include <utility>

namespace bgf {

class InfinityBoard : public Board<char> {
private:
    char blank_symbol = '.';
    std::deque<std::pair<int, int>> move_history;

    void remove_oldest_move();
    bool three_in_a_row(char sym) const;

public:
    InfinityBoard();

    bool update_board(Move<char>* move) override;
    bool is_win(Player<char>* player) override;
    bool is_lose(Player<char>* player) override;
    bool is_draw(Player<char>* player) override;
    bool game_is_over(Player<char>* player) override;
};

class InfinityUI : public ConsoleUI<char> {
public:
    InfinityUI();
    Move<char>* get_move(Player<char>* player) override;
};

} 
