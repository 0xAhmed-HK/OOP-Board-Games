#define NOMINMAX
#include <windows.h>
#include <string>
#include <vector>
#include <array>
#include <memory>
#include <optional>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <algorithm>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Misere_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "Word_Game.h"
#include "Game7_4x4.h"
#include "Game8_Pyramid.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"
#include "FiveByFive_Game.h"

namespace {

constexpr int ID_COMBO_GAME = 101;
constexpr int ID_COMBO_P1   = 102;
constexpr int ID_COMBO_P2   = 103;
constexpr int ID_EDIT_VAL   = 104;
constexpr int ID_BTN_START  = 105;
constexpr int ID_TIMER_AI   = 201;

enum class GameId {
    ClassicXO = 0,
    MisereXO,
    DiamondXO,
    SUSGame,
    FourInARow,
    WordXO,
    Sliding4x4,
    PyramidXO,
    NumericalXO,
    InfinityXO,
    MemoryXO,
    FiveByFiveXO
};

class DiamondDisplayBoard : public bgf::Board<char> {
public:
    DiamondDisplayBoard() : bgf::Board<char>(5, 5, '.') {}
    bool update_board(const bgf::Move<char>& move) override {
        int r = move.get_x();
        int c = move.get_y();
        if (r < 0 || r >= 5 || c < 0 || c >= 5) return false;
        if (std::abs(r - 2) + std::abs(c - 2) > 2) return false;
        if (board[r][c] != '.') return false;
        board[r][c] = move.get_symbol();
        ++n_moves;
        return true;
    }
    bool is_win(const bgf::Player<char>&) const override { return false; }
    bool is_lose(const bgf::Player<char>&) const override { return false; }
    bool is_draw(const bgf::Player<char>&) const override { return n_moves >= 13; }
    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<DiamondDisplayBoard>(*this);
    }
};

struct IGuiSession {
    virtual ~IGuiSession() = default;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual std::string title() const = 0;
    virtual std::string hint() const = 0;
    virtual bool is_game_over() const = 0;
    virtual std::string status_message() const = 0;
    virtual std::string current_turn_label() const = 0;
    virtual bool current_player_is_human() const = 0;
    virtual char p1_symbol_char() const = 0;
    virtual char p2_symbol_char() const = 0;
    virtual bool is_cell_active(int r, int c) const = 0;
    virtual bool is_cell_selected(int r, int c) const = 0;
    virtual std::string cell_text(int r, int c) const = 0;
    virtual bool handle_click(int r, int c, const std::string& inputText, std::string& outMsg) = 0;
    virtual bool step_ai(std::string& outMsg) = 0;
};

template <typename BoardT>
class CharGuiSession : public IGuiSession {
private:
    GameId id_;
    int rows_;
    int cols_;
    std::string title_;
    std::string hint_;
    std::shared_ptr<BoardT> board_;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players_;
    bgf::GameEngine<char> engine_;
    std::optional<std::pair<int, int>> selectedOrigin_;

public:
    CharGuiSession(
        GameId id,
        int r,
        int c,
        std::string t,
        std::string h,
        std::shared_ptr<BoardT> b,
        std::array<std::shared_ptr<bgf::Player<char>>, 2> p
    )
        : id_(id),
          rows_(r),
          cols_(c),
          title_(std::move(t)),
          hint_(std::move(h)),
          board_(std::move(b)),
          players_(std::move(p)),
          engine_(board_, players_, nullptr) {}

    int rows() const override { return rows_; }
    int cols() const override { return cols_; }
    std::string title() const override { return title_; }
    std::string hint() const override { return hint_; }

    bool is_game_over() const override {
        return engine_.get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    std::string status_message() const override {
        return engine_.get_status_message();
    }

    std::string current_turn_label() const override {
        const auto& cp = engine_.get_current_player();
        return cp.get_name() + " (" + std::string(1, cp.get_symbol()) + ")'s turn";
    }

    bool current_player_is_human() const override {
        return engine_.get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    char p1_symbol_char() const override {
        return players_[0]->get_symbol();
    }

    char p2_symbol_char() const override {
        return players_[1]->get_symbol();
    }

    bool is_cell_active(int r, int c) const override {
        if (id_ == GameId::PyramidXO) {
            if (r == 0) return c == 2;
            if (r == 1) return c >= 1 && c <= 3;
            if (r == 2) return c >= 0 && c <= 4;
            return false;
        }
        if (id_ == GameId::DiamondXO) {
            return (std::abs(r - 2) + std::abs(c - 2)) <= 2;
        }
        return true;
    }

    bool is_cell_selected(int r, int c) const override {
        return selectedOrigin_.has_value() &&
               selectedOrigin_->first == r &&
               selectedOrigin_->second == c;
    }

    std::string cell_text(int r, int c) const override {
        const auto& disp = board_->get_display_matrix();
        if (r < 0 || r >= static_cast<int>(disp.size()) ||
            c < 0 || c >= static_cast<int>(disp[r].size())) {
            return "";
        }
        char ch = disp[r][c];
        if (ch == ' ' || ch == '.' || ch == '#') return "";
        return std::string(1, ch);
    }

    bool handle_click(int r, int c, const std::string& inputText, std::string& outMsg) override {
        if (is_game_over() || !current_player_is_human()) return false;
        if (!is_cell_active(r, c)) {
            outMsg = "Choose a cell inside the active board shape.";
            return false;
        }

        const auto& cp = engine_.get_current_player();
        char sym = cp.get_symbol();

        if (id_ == GameId::WordXO) {
            char chosen = 0;
            for (char ch : inputText) {
                if (std::isalpha(static_cast<unsigned char>(ch))) {
                    chosen = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                    break;
                }
            }
            if (chosen == 0) {
                outMsg = "Type a letter A-Z in the Input box first.";
                return false;
            }
            sym = chosen;
        }

        if (id_ == GameId::FourInARow) {
            bgf::Move<char> mv(c, 0, sym);
            if (!engine_.submit_move(mv)) {
                outMsg = "Column is full or invalid move.";
                return false;
            }
            outMsg = is_game_over() ? status_message() : current_turn_label();
            return true;
        }

        if (id_ == GameId::Sliding4x4) {
            if (!selectedOrigin_.has_value()) {
                selectedOrigin_ = std::make_pair(r, c);
                outMsg = "Selected (" + std::to_string(r) + "," + std::to_string(c) + "). Click an adjacent empty cell.";
                return true;
            }
            auto orig = *selectedOrigin_;
            selectedOrigin_.reset();
            bgf::Move<char> mv(r, c, sym, orig.first, orig.second);
            if (!engine_.submit_move(mv)) {
                outMsg = "Invalid slide move. Move one step horizontally or vertically.";
                return false;
            }
            outMsg = is_game_over() ? status_message() : current_turn_label();
            return true;
        }

        bgf::Move<char> mv(r, c, sym);
        if (!engine_.submit_move(mv)) {
            outMsg = "Invalid move. Try another cell or input.";
            return false;
        }
        outMsg = is_game_over() ? status_message() : current_turn_label();
        return true;
    }

    bool step_ai(std::string& outMsg) override {
        if (is_game_over() || current_player_is_human()) return false;
        if (!engine_.step_ai()) return false;
        outMsg = is_game_over() ? status_message() : current_turn_label();
        return true;
    }
};

class NumericalGuiSession : public IGuiSession {
private:
    std::shared_ptr<NumericalBoard> board_;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players_;
    bgf::GameEngine<int> engine_;

public:
    NumericalGuiSession(
        std::shared_ptr<NumericalBoard> b,
        std::array<std::shared_ptr<bgf::Player<int>>, 2> p
    )
        : board_(std::move(b)),
          players_(std::move(p)),
          engine_(board_, players_, nullptr) {}

    int rows() const override { return 3; }
    int cols() const override { return 3; }
    std::string title() const override { return "9. Numerical Tic-Tac-Toe (3x3)"; }
    std::string hint() const override {
        return "P1 uses odd (1,3,5,7,9), P2 uses even (2,4,6,8). Type number in Input box and click a cell to sum to 15.";
    }

    bool is_game_over() const override {
        return engine_.get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    std::string status_message() const override {
        return engine_.get_status_message();
    }

    std::string current_turn_label() const override {
        const auto& cp = engine_.get_current_player();
        std::string parity = (cp.get_symbol() == 1) ? "Odd 1..9" : "Even 2..8";
        return cp.get_name() + " (" + parity + ")'s turn";
    }

    bool current_player_is_human() const override {
        return engine_.get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    char p1_symbol_char() const override { return '1'; }
    char p2_symbol_char() const override { return '2'; }
    bool is_cell_active(int, int) const override { return true; }
    bool is_cell_selected(int, int) const override { return false; }

    std::string cell_text(int r, int c) const override {
        const auto& disp = board_->get_display_matrix();
        if (r < 0 || r >= 3 || c < 0 || c >= 3) return "";
        int v = disp[r][c];
        return (v == 0) ? "" : std::to_string(v);
    }

    bool handle_click(int r, int c, const std::string& inputText, std::string& outMsg) override {
        if (is_game_over() || !current_player_is_human()) return false;
        int num = std::atoi(inputText.c_str());
        if (num < 1 || num > 9) {
            outMsg = "Enter a number 1-9 in the Input box first.";
            return false;
        }
        bgf::Move<int> mv(r, c, num);
        if (!engine_.submit_move(mv)) {
            outMsg = "Invalid number or cell for this turn.";
            return false;
        }
        outMsg = is_game_over() ? status_message() : current_turn_label();
        return true;
    }

    bool step_ai(std::string& outMsg) override {
        if (is_game_over() || current_player_is_human()) return false;
        if (!engine_.step_ai()) return false;
        outMsg = is_game_over() ? status_message() : current_turn_label();
        return true;
    }
};

struct AppState {
    HWND hwnd = nullptr;
    HWND comboGame = nullptr;
    HWND comboP1 = nullptr;
    HWND comboP2 = nullptr;
    HWND editInput = nullptr;
    HWND btnStart = nullptr;

    HFONT fontTitle = nullptr;
    HFONT fontUI = nullptr;
    HFONT fontSmall = nullptr;
    HFONT fontCell = nullptr;

    HBRUSH brushBg = nullptr;
    HBRUSH brushPanel = nullptr;
    HBRUSH brushEmpty = nullptr;
    HBRUSH brushP1 = nullptr;
    HBRUSH brushP2 = nullptr;
    HBRUSH brushSelected = nullptr;
    HBRUSH brushOther = nullptr;

    std::unique_ptr<IGuiSession> session;
    std::vector<RECT> cellRects;
    std::string bannerText = "Ready";
};

AppState gApp;

std::shared_ptr<bgf::Player<char>> makeCharPlayer(
    GameId id,
    int slot,
    const std::string& name,
    char sym,
    int mode
) {
    if (mode == 0) {
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    }
    if (mode == 2) {
        return std::make_shared<bgf::RandomPlayer<char>>(name + " Bot", sym);
    }

    switch (id) {
        case GameId::ClassicXO:
            return std::make_shared<XOMinimaxPlayer>(name + " AI", sym);
        case GameId::MisereXO:
            return std::make_shared<MisereMinimaxPlayer>(name + " AI", sym);
        case GameId::SUSGame:
            return std::make_shared<SUSMinimaxPlayer>(name + " AI", sym, slot);
        case GameId::FourInARow:
            return std::make_shared<FourAI>(name + " AI", sym);
        case GameId::Sliding4x4:
            return std::make_shared<Sliding4AIPlayer>(name + " AI", sym);
        case GameId::PyramidXO:
            return std::make_shared<PyramidAIPlayer>(name + " AI", sym);
        case GameId::MemoryXO:
            return std::make_shared<MemoryAI>(name + " AI", sym);
        case GameId::DiamondXO:
        case GameId::WordXO:
        case GameId::InfinityXO:
        case GameId::FiveByFiveXO:
        default:
            return std::make_shared<bgf::RandomPlayer<char>>(name + " Bot", sym);
    }
}

void startSelectedSession(GameId id, int p1Mode, int p2Mode) {
    if (id == GameId::NumericalXO) {
        auto b = std::make_shared<NumericalBoard>();
        auto p1 = (p1Mode == 1)
            ? std::static_pointer_cast<bgf::Player<int>>(std::make_shared<NumericalAIPlayer>("Player 1 AI", 1))
            : (p1Mode == 2)
                ? std::static_pointer_cast<bgf::Player<int>>(std::make_shared<bgf::RandomPlayer<int>>("Player 1 Bot", 1))
                : std::static_pointer_cast<bgf::Player<int>>(std::make_shared<bgf::Player<int>>("Player 1", 1, bgf::PlayerType::HUMAN));

        auto p2 = (p2Mode == 1)
            ? std::static_pointer_cast<bgf::Player<int>>(std::make_shared<NumericalAIPlayer>("Player 2 AI", 2))
            : (p2Mode == 2)
                ? std::static_pointer_cast<bgf::Player<int>>(std::make_shared<bgf::RandomPlayer<int>>("Player 2 Bot", 2))
                : std::static_pointer_cast<bgf::Player<int>>(std::make_shared<bgf::Player<int>>("Player 2", 2, bgf::PlayerType::HUMAN));

        auto sess = std::make_unique<NumericalGuiSession>(b, std::array<std::shared_ptr<bgf::Player<int>>, 2>{p1, p2});
        gApp.bannerText = sess->current_turn_label();
        gApp.session = std::move(sess);
        return;
    }

    char s1 = (id == GameId::SUSGame) ? 'S' : 'X';
    char s2 = (id == GameId::SUSGame) ? 'U' : 'O';
    auto p1 = makeCharPlayer(id, 0, "Player 1", s1, p1Mode);
    auto p2 = makeCharPlayer(id, 1, "Player 2", s2, p2Mode);
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players{p1, p2};

    switch (id) {
        case GameId::ClassicXO: {
            auto b = std::make_shared<XOBoard>();
            auto s = std::make_unique<CharGuiSession<XOBoard>>(
                id, 3, 3, "1. Classic X-O (3x3)",
                "Get 3 in a row, column, or diagonal to win.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::MisereXO: {
            auto b = std::make_shared<MisereBoard>();
            auto s = std::make_unique<CharGuiSession<MisereBoard>>(
                id, 3, 3, "2. Misere Tic-Tac-Toe (3x3)",
                "Avoid making 3 in a row; completing 3 makes you lose.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::DiamondXO: {
            auto b = std::make_shared<DiamondDisplayBoard>();
            auto s = std::make_unique<CharGuiSession<DiamondDisplayBoard>>(
                id, 5, 5, "3. Diamond Tic-Tac-Toe (5x5)",
                "Complete a line of 3 and a line of 4 in different directions.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::SUSGame: {
            auto b = std::make_shared<SUSBoard>(s1, s2);
            auto s = std::make_unique<CharGuiSession<SUSBoard>>(
                id, 3, 3, "4. SUS (3x3)",
                "Form S-U-S sequences horizontally, vertically, or diagonally.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::FourInARow: {
            auto b = std::make_shared<FourBoard>();
            auto s = std::make_unique<CharGuiSession<FourBoard>>(
                id, 6, 7, "5. Four-in-a-Row (6x7)",
                "Click any column to drop your token to the lowest open row.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::WordXO: {
            auto b = std::make_shared<WordBoard>();
            auto s = std::make_unique<CharGuiSession<WordBoard>>(
                id, 3, 3, "6. Word Tic-Tac-Toe (3x3)",
                "Type a letter A-Z in the Input box and click a cell to form a 3-letter word.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::Sliding4x4: {
            auto b = std::make_shared<Sliding4Board>();
            auto s = std::make_unique<CharGuiSession<Sliding4Board>>(
                id, 4, 4, "7. 4x4 Tic-Tac-Toe",
                "Click one of your tokens to select it, then click an adjacent empty square.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::PyramidXO: {
            auto b = std::make_shared<PyramidBoard>();
            auto s = std::make_unique<CharGuiSession<PyramidBoard>>(
                id, 3, 5, "8. Pyramid Tic-Tac-Toe",
                "Align 3 marks on the pyramid grid (top 1, middle 3, base 5).", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::InfinityXO: {
            auto b = std::make_shared<InfinityBoard>('.');
            auto s = std::make_unique<CharGuiSession<InfinityBoard>>(
                id, 3, 3, "10. Infinity Tic-Tac-Toe (3x3)",
                "After 6 total moves, the oldest mark disappears on each turn.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::MemoryXO: {
            auto b = std::make_shared<MemoryBoard>();
            auto s = std::make_unique<CharGuiSession<MemoryBoard>>(
                id, 3, 3, "11. Memory Tic-Tac-Toe (3x3)",
                "Placed marks stay hidden on screen—remember where each mark is!", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
        case GameId::FiveByFiveXO:
        default: {
            auto b = std::make_shared<FiveByFiveBoard>();
            auto s = std::make_unique<CharGuiSession<FiveByFiveBoard>>(
                GameId::FiveByFiveXO, 5, 5, "12. 5x5 Tic-Tac-Toe",
                "24 moves total on 5x5; most three-in-a-row sequences wins.", b, players);
            gApp.bannerText = s->current_turn_label();
            gApp.session = std::move(s);
            break;
        }
    }
}

void runAiTurnIfReady() {
    if (!gApp.session) return;
    if (gApp.session->step_ai(gApp.bannerText)) {
        InvalidateRect(gApp.hwnd, nullptr, FALSE);
    }
}

std::string readInputBox() {
    char buf[64] = {0};
    GetWindowTextA(gApp.editInput, buf, sizeof(buf));
    return std::string(buf);
}

void drawBoardArea(HDC hdc, const RECT& area) {
    if (!gApp.session) return;

    int rCount = gApp.session->rows();
    int cCount = gApp.session->cols();

    int availW = area.right - area.left - 44;
    int availH = area.bottom - area.top - 44;
    int gap = 9;
    int cellSize = std::max(40, std::min(availW / std::max(1, cCount), availH / std::max(1, rCount)) - gap);

    int gridW = cCount * (cellSize + gap) - gap;
    int gridH = rCount * (cellSize + gap) - gap;
    int startX = area.left + (area.right - area.left - gridW) / 2;
    int startY = area.top + (area.bottom - area.top - gridH) / 2;

    gApp.cellRects.assign(rCount * cCount, RECT{0, 0, 0, 0});

    for (int r = 0; r < rCount; ++r) {
        for (int c = 0; c < cCount; ++c) {
            RECT rc;
            rc.left = startX + c * (cellSize + gap);
            rc.top = startY + r * (cellSize + gap);
            rc.right = rc.left + cellSize;
            rc.bottom = rc.top + cellSize;
            gApp.cellRects[r * cCount + c] = rc;

            if (!gApp.session->is_cell_active(r, c)) continue;

            std::string txt = gApp.session->cell_text(r, c);
            bool selected = gApp.session->is_cell_selected(r, c);

            HBRUSH br = gApp.brushEmpty;
            COLORREF fg = RGB(245, 243, 255);

            if (selected) {
                br = gApp.brushSelected;
                fg = RGB(30, 27, 75);
            } else if (!txt.empty()) {
                char firstCh = txt[0];
                if (firstCh == gApp.session->p1_symbol_char()) {
                    br = gApp.brushP1;
                    fg = RGB(4, 47, 46);
                } else if (firstCh == gApp.session->p2_symbol_char()) {
                    br = gApp.brushP2;
                    fg = RGB(76, 5, 25);
                } else {
                    br = gApp.brushOther;
                    fg = RGB(255, 255, 255);
                }
            }

            FillRect(hdc, &rc, br);

            HPEN borderPen = CreatePen(PS_SOLID, 2, RGB(129, 140, 248));
            HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, borderPen));
            HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(hdc, GetStockObject(NULL_BRUSH)));
            RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 14, 14);
            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(borderPen);

            if (!txt.empty()) {
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, fg);
                HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, gApp.fontCell));
                DrawTextA(hdc, txt.c_str(), -1, &rc, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
                SelectObject(hdc, oldFont);
            }
        }
    }
}

void positionControls(int width) {
    int x = 20;
    MoveWindow(gApp.comboGame, x, 56, 255, 280, TRUE);
    MoveWindow(gApp.comboP1, x + 265, 56, 125, 150, TRUE);
    MoveWindow(gApp.comboP2, x + 398, 56, 125, 150, TRUE);
    MoveWindow(gApp.editInput, x + 531, 56, 75, 28, TRUE);
    MoveWindow(gApp.btnStart, std::max(x + 616, width - 145), 54, 125, 32, TRUE);
}

void initGdiPalette() {
    gApp.fontTitle = CreateFontA(23, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    gApp.fontUI = CreateFontA(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    gApp.fontSmall = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    gApp.fontCell = CreateFontA(29, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    // Royal Plum, Teal, Coral & Gold palette
    gApp.brushBg = CreateSolidBrush(RGB(24, 18, 43));
    gApp.brushPanel = CreateSolidBrush(RGB(42, 33, 69));
    gApp.brushEmpty = CreateSolidBrush(RGB(67, 56, 102));
    gApp.brushP1 = CreateSolidBrush(RGB(45, 212, 191));
    gApp.brushP2 = CreateSolidBrush(RGB(251, 113, 133));
    gApp.brushSelected = CreateSolidBrush(RGB(250, 204, 21));
    gApp.brushOther = CreateSolidBrush(RGB(167, 139, 250));
}

void freeGdiPalette() {
    HGDIOBJ items[] = {
        gApp.fontTitle, gApp.fontUI, gApp.fontSmall, gApp.fontCell,
        gApp.brushBg, gApp.brushPanel, gApp.brushEmpty,
        gApp.brushP1, gApp.brushP2, gApp.brushSelected, gApp.brushOther
    };
    for (auto obj : items) {
        if (obj) DeleteObject(obj);
    }
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            gApp.hwnd = hwnd;
            initGdiPalette();

            gApp.comboGame = CreateWindowExA(0, "COMBOBOX", nullptr,
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                0, 0, 240, 280, hwnd, reinterpret_cast<HMENU>(ID_COMBO_GAME), nullptr, nullptr);

            const char* gameNames[] = {
                "1. Classic X-O (3x3)",
                "2. Misere Tic-Tac-Toe (3x3)",
                "3. Diamond Tic-Tac-Toe (5x5)",
                "4. SUS (3x3)",
                "5. Four-in-a-Row (6x7)",
                "6. Word Tic-Tac-Toe (3x3)",
                "7. 4x4 Tic-Tac-Toe",
                "8. Pyramid Tic-Tac-Toe",
                "9. Numerical Tic-Tac-Toe",
                "10. Infinity Tic-Tac-Toe",
                "11. Memory Tic-Tac-Toe",
                "12. 5x5 Tic-Tac-Toe"
            };
            for (const char* name : gameNames) {
                SendMessageA(gApp.comboGame, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name));
            }
            SendMessageA(gApp.comboGame, CB_SETCURSEL, 0, 0);

            const char* playerModes[] = { "Human", "Smart AI", "Random" };
            gApp.comboP1 = CreateWindowExA(0, "COMBOBOX", nullptr,
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                0, 0, 120, 140, hwnd, reinterpret_cast<HMENU>(ID_COMBO_P1), nullptr, nullptr);
            gApp.comboP2 = CreateWindowExA(0, "COMBOBOX", nullptr,
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                0, 0, 120, 140, hwnd, reinterpret_cast<HMENU>(ID_COMBO_P2), nullptr, nullptr);

            for (const char* m : playerModes) {
                SendMessageA(gApp.comboP1, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(m));
                SendMessageA(gApp.comboP2, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(m));
            }
            SendMessageA(gApp.comboP1, CB_SETCURSEL, 0, 0);
            SendMessageA(gApp.comboP2, CB_SETCURSEL, 1, 0);

            gApp.editInput = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | ES_CENTER | ES_UPPERCASE,
                0, 0, 70, 26, hwnd, reinterpret_cast<HMENU>(ID_EDIT_VAL), nullptr, nullptr);

            gApp.btnStart = CreateWindowExA(0, "BUTTON", "New Game",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                0, 0, 120, 30, hwnd, reinterpret_cast<HMENU>(ID_BTN_START), nullptr, nullptr);

            HWND ctrls[] = { gApp.comboGame, gApp.comboP1, gApp.comboP2, gApp.editInput, gApp.btnStart };
            for (HWND c : ctrls) {
                SendMessageA(c, WM_SETFONT, reinterpret_cast<WPARAM>(gApp.fontUI), TRUE);
            }

            startSelectedSession(GameId::ClassicXO, 0, 1);
            runAiTurnIfReady();
            SetTimer(hwnd, ID_TIMER_AI, 220, nullptr);
            return 0;
        }

        case WM_SIZE: {
            positionControls(LOWORD(lParam));
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            if (id == ID_BTN_START || (id == ID_COMBO_GAME && code == CBN_SELCHANGE)) {
                int gSel = static_cast<int>(SendMessageA(gApp.comboGame, CB_GETCURSEL, 0, 0));
                int p1Sel = static_cast<int>(SendMessageA(gApp.comboP1, CB_GETCURSEL, 0, 0));
                int p2Sel = static_cast<int>(SendMessageA(gApp.comboP2, CB_GETCURSEL, 0, 0));
                if (gSel < 0) gSel = 0;
                if (p1Sel < 0) p1Sel = 0;
                if (p2Sel < 0) p2Sel = 1;

                startSelectedSession(static_cast<GameId>(gSel), p1Sel, p2Sel);
                runAiTurnIfReady();
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            return 0;
        }

        case WM_TIMER: {
            if (wParam == ID_TIMER_AI) {
                runAiTurnIfReady();
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            if (!gApp.session) return 0;
            POINT pt{LOWORD(lParam), HIWORD(lParam)};
            int rCount = gApp.session->rows();
            int cCount = gApp.session->cols();

            for (int r = 0; r < rCount; ++r) {
                for (int c = 0; c < cCount; ++c) {
                    const RECT& rc = gApp.cellRects[r * cCount + c];
                    if (PtInRect(&rc, pt)) {
                        std::string val = readInputBox();
                        bool moved = gApp.session->handle_click(r, c, val, gApp.bannerText);
                        if (moved) {
                            runAiTurnIfReady();
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            RECT client;
            GetClientRect(hwnd, &client);
            FillRect(hdc, &client, gApp.brushBg);

            SetBkMode(hdc, TRANSPARENT);
            HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, gApp.fontTitle));
            SetTextColor(hdc, RGB(255, 255, 255));
            RECT titleRc{20, 14, client.right - 20, 46};
            DrawTextA(hdc, "FCAI CS213 Board Games Suite — GUI", -1, &titleRc, DT_SINGLELINE | DT_LEFT | DT_VCENTER);

            SelectObject(hdc, gApp.fontSmall);
            SetTextColor(hdc, RGB(196, 181, 253));
            RECT lblP1{285, 36, 330, 54};
            RECT lblP2{418, 36, 463, 54};
            RECT lblRc{551, 36, 626, 54};
            DrawTextA(hdc, "P1", -1, &lblP1, DT_SINGLELINE | DT_LEFT | DT_VCENTER);
            DrawTextA(hdc, "P2", -1, &lblP2, DT_SINGLELINE | DT_LEFT | DT_VCENTER);
            DrawTextA(hdc, "Letter/Num:", -1, &lblRc, DT_SINGLELINE | DT_LEFT | DT_VCENTER);

            RECT boardPanel{20, 98, client.right - 20, client.bottom - 54};
            FillRect(hdc, &boardPanel, gApp.brushPanel);
            drawBoardArea(hdc, boardPanel);

            SelectObject(hdc, gApp.fontUI);
            SetTextColor(hdc, RGB(45, 212, 191));
            RECT statusRc{20, client.bottom - 46, client.right - 20, client.bottom - 24};
            DrawTextA(hdc, gApp.bannerText.c_str(), -1, &statusRc, DT_SINGLELINE | DT_LEFT | DT_VCENTER);

            SelectObject(hdc, gApp.fontSmall);
            SetTextColor(hdc, RGB(196, 181, 253));
            RECT hintRc{20, client.bottom - 24, client.right - 20, client.bottom - 4};
            std::string h = gApp.session ? gApp.session->hint() : "";
            DrawTextA(hdc, h.c_str(), -1, &hintRc, DT_SINGLELINE | DT_LEFT | DT_VCENTER);

            SelectObject(hdc, oldFont);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY: {
            KillTimer(hwnd, ID_TIMER_AI);
            freeGdiPalette();
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc{};
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "CS213AllGamesRoyalGUI";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0,
        wc.lpszClassName,
        "FCAI CS213 - Board Games Suite (GUI)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 840, 680,
        nullptr, nullptr, hInstance, nullptr
    );

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}
