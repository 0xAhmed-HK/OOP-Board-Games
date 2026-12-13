#include "FiveByFive_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}
bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}
int FiveByFiveBoard::count_sequences(char s) const {
     int count_seq = 0;

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 3; ++j) {
           
            if (board[i][j] == s && board[i][j + 1] == s && board[i][j + 2] == s) {
                ++count_seq;
            }
            if (board[j][i] == s && board[j + 1][i] == s && board[j + 2][i] == s) {
                ++count_seq;
            }
            
            
        }
        
        
        
    }

    for (int r=0; r < 3; ++r) {
            for (int c=0; c < 3; ++c) {
                if (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) {
                    ++count_seq;
                }
                if (board[r][c + 2] == s && board[r + 1][c + 1] == s && board[r + 2][c] == s) {
                    ++count_seq;
                }
            }

            
        }

    return count_seq;
}
bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    if (n_moves < 24) {
        return false;
    }
    else if (count_sequences(sym) > count_sequences((sym == 'X') ? 'O' : 'X')) {
        return true;
    } 
    else {
        return false;
    }
    
}
bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    if (n_moves < 24) {
        return false;
    }
    else if (count_sequences(sym) < count_sequences((sym == 'X') ? 'O' : 'X')) {
        return true;
    } 
    else {
        return false;
    }
    
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    if (n_moves == 24 && count_sequences(sym) == count_sequences((sym == 'X') ? 'O' : 'X')) {
        return true;
    } else {
        return false;
    }
}
std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}
std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(3) {

}
std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        std::string label = (i == 0) ? "Player 1" : "Player 2";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        char symbol = (i == 0) ? 'X' : 'O';

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = std::make_shared<bgf::Player<char>>(name,symbol,bgf::PlayerType::HUMAN);
        } else if (type == bgf::PlayerType::RANDOM|| type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name,symbol);
        }
    }
    return players;



}
std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter your move (row and column): ";
    while (!(std::cin >> x >> y) || x < 0 || x >= 5 || y < 0 || y >= 5) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers between 0 and 4: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}