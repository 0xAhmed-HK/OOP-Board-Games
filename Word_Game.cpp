
#include "Word_Game.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <string>
#include <limits>

using namespace std;

//  Dictionary 

namespace {

    set<string> dictionary;

    void load_dictionary() {
        if (!dictionary.empty())
            return;

        ifstream file("dic.txt");

        // Try another common project location
        if (!file.is_open())
            file.open("CPP/dic.txt");

        if (!file.is_open()) {
            cerr << "Error: dic.txt could not be opened!\n";
            return;
        }

        string word;

        while (file >> word) {
            transform(word.begin(), word.end(), word.begin(),
                [](unsigned char c) {
                    return static_cast<char>(toupper(c));
                });

            if (word.length() == 3)
                dictionary.insert(word);
        }

        file.close();
    }

    bool is_valid_word(const string& word) {
        load_dictionary();
        return dictionary.find(word) != dictionary.end();
    }

    const int winning_lines[8][3] = {
        {0, 1, 2},
        {3, 4, 5},
        {6, 7, 8},
        {0, 3, 6},
        {1, 4, 7},
        {2, 5, 8},
        {0, 4, 8},
        {2, 4, 6}
    };

    string get_line_word(
        const vector<vector<char>>& matrix,
        const int line[3])
    {
        string word;

        for (int index : {line[0], line[1], line[2]}) {
            int row = index / 3;
            int col = index % 3;

            word += matrix[row][col];
        }

        return word;
    }

    bool has_valid_word(const vector<vector<char>>& matrix) {
        for (const auto& line : winning_lines) {
            string word = get_line_word(matrix, line);

            if (word.find(' ') == string::npos &&
                is_valid_word(word)) {
                return true;
            }
        }

        return false;
    }

}

//  WordBoard 

WordBoard::WordBoard() : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary();
}

bool WordBoard::update_board(const bgf::Move<char>& move) {

    int row = move.get_x();
    int col = move.get_y();

    char letter = static_cast<char>(
        toupper(static_cast<unsigned char>(move.get_symbol()))
    );

    if (!in_bounds(row, col))
        return false;

    if (board[row][col] != BLANK)
        return false;

    if (!isalpha(static_cast<unsigned char>(letter)))
        return false;

    board[row][col] = letter;
    n_moves++;

    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {

    int row = move.get_x();
    int col = move.get_y();

    if (!in_bounds(row, col))
        return false;

    if (board[row][col] == BLANK)
        return false;

    board[row][col] = BLANK;
    n_moves--;

    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {

    return has_valid_word(board);
}

bool WordBoard::is_lose(const bgf::Player<char>& player) const {
    return false;
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {

    return n_moves == 9 && !has_valid_word(board);
}

unique_ptr<bgf::Board<char>> WordBoard::clone() const {

    return make_unique<WordBoard>(*this);
}

vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {

    vector<bgf::Move<char>> moves;

    char letter = static_cast<char>(
        toupper(static_cast<unsigned char>(symbol))
    );

    if (!isalpha(static_cast<unsigned char>(letter)))
        return moves;

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < columns; col++) {

            if (board[row][col] == BLANK)
                moves.emplace_back(row, col, letter);
        }
    }

    return moves;
}

int WordBoard::count_sequences(char s) const {

    int count = 0;

    for (const auto& line : winning_lines) {

        string word = get_line_word(board, line);

        if (word.find(' ') == string::npos &&
            word.find(s) != string::npos &&
            is_valid_word(word)) {
            count++;
        }
    }

    return count;
}

//  Computer Player 

namespace {

    class WordComputerPlayer : public bgf::Player<char> {

    private:
        bool smart;
        mt19937 rng{ random_device{}() };

    public:
        WordComputerPlayer(
            string name,
            char symbol,
            bgf::PlayerType type,
            bool smartMode
        )
            : bgf::Player<char>(name, symbol, type),
              smart(smartMode) {
        }

        optional<bgf::Move<char>> choose_move() override {

            const bgf::Board<char>* base = this->get_board_ptr();

            if (!base)
                return nullopt;

            const auto& currentBoard = base->get_board_matrix();

            vector<bgf::Move<char>> possibleMoves;

            // Smart AI: first search for a move that creates a word.
            if (smart) {

                for (int row = 0; row < 3; row++) {
                    for (int col = 0; col < 3; col++) {

                        if (currentBoard[row][col] != ' ')
                            continue;

                        for (char letter = 'A'; letter <= 'Z'; letter++) {

                            auto testBoard = currentBoard;
                            testBoard[row][col] = letter;

                            if (has_valid_word(testBoard)) {
                                return bgf::Move<char>(
                                    row, col, letter
                                );
                            }
                        }
                    }
                }
            }

            // Otherwise, choose a random empty cell and letter.
            for (int row = 0; row < 3; row++) {
                for (int col = 0; col < 3; col++) {

                    if (currentBoard[row][col] == ' ') {

                        uniform_int_distribution<int> letterDist(0, 25);

                        char letter = static_cast<char>(
                            'A' + letterDist(rng)
                        );

                        possibleMoves.emplace_back(
                            row, col, letter
                        );
                    }
                }
            }

            if (possibleMoves.empty())
                return nullopt;

            uniform_int_distribution<int> moveDist(
                0,
                static_cast<int>(possibleMoves.size()) - 1
            );

            return possibleMoves[moveDist(rng)];
        }
    };

}

//  WordConsoleUI

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2>
WordConsoleUI::setup_players() {

    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; i++) {

        string label = (i == 0) ? "Player 1" : "Player 2";

        string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);

        char symbol = (i == 0) ? 'X' : 'O';

        if (type == bgf::PlayerType::HUMAN) {

            players[i] = make_shared<bgf::Player<char>>(
                name, symbol, type
            );
        }
        else {

            bool smart = (type == bgf::PlayerType::AI);

            players[i] = make_shared<WordComputerPlayer>(
                name, symbol, type, smart
            );
        }
    }

    return players;
}

optional<bgf::Move<char>>
WordConsoleUI::get_human_move(const bgf::Player<char>& player) {

    int row, col;
    char letter;

    cout << player.get_name()
         << ", enter row, column and letter (example: 0 1 A): ";

    if (!(cin >> row >> col >> letter)) {

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        return nullopt;
    }

    letter = static_cast<char>(
        toupper(static_cast<unsigned char>(letter))
    );

    return bgf::Move<char>(row, col, letter);
}
