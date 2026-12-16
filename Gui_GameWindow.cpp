// ============================================================================
//  Gui_GameWindow.cpp
//  ONE generic window used by every game. It never includes a game header:
//  it only talks to the GameAdapter interface.
//
//  Two screens inside the same window:
//    SETUP  - like the console menu: for each player a name and a type
//             (Human / Random computer / Smart AI - only if the game has one)
//    GAME   - the board. Same flow as the doctor's XO example:
//               click on a cell -> adapter.play()          (= GameEngine::submit_move)
//               computer's turn -> worker thread           (= GameEngine::step_ai)
//               afterwards      -> refresh() reads the board again and repaints
//
//  Everything is drawn by us in WM_PAINT (no child controls) so it can have the
//  pixel look. Mouse clicks are matched against the same rectangles used for drawing.
// ============================================================================
#include "Gui_GameWindow.h"
#include <atomic>
#include <memory>
#include <string>
#include <vector>

using namespace theme;

namespace {

constexpr UINT     WM_AI_DONE = WM_APP + 1;   // posted by the worker thread: wParam = 1 (moved) / 0 (no move), lParam = epoch
constexpr UINT_PTR TIMER_TICK = 1;
constexpr int      CLIENT_W   = 600;
constexpr int      MARGIN     = 20;
constexpr int      GAP        = 6;
constexpr size_t   NAME_MAX   = 14;

enum ItemId {
    ID_MENU = 1, ID_RESTART = 2, ID_SETUP = 3, ID_HELP = 4, ID_START = 5,
    ID_CELL = 1000, ID_PAL = 2000, ID_NAME = 3000, ID_KIND = 3100
};

struct Item { RECT rc; int id; };

struct GameWin {
    HWND hwnd = nullptr;
    HWND launcher = nullptr;
    std::shared_ptr<GameAdapter> (*factory)() = nullptr;
    std::shared_ptr<GameAdapter> game;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    int epoch = 0;                        // changes every time a new game starts: late answers of old threads are ignored

    // fixed info (read once)
    std::string title, rules, pal_title, label[2];
    bool smart = false, column_drop = false;

    // setup screen
    bool setup = true;
    PlayerSpec spec[2];
    bool edited[2] = { false, false };    // did the user type the name himself?
    int  focus = 0;                       // which name box has the keyboard (-1 none)
    std::string pname[2];                 // names of the running game

    // state
    bool thinking = false, help = false, counted = false, tracking = false;
    int  selected = -1;                   // chosen palette tile
    int  hover = 0;                       // id of the item under the mouse
    int  tick = 0;
    int  scores[3] = { 0, 0, 0 };         // player 1 wins, draws, player 2 wins
    std::string hint, warning;

    // snapshot of the game, refreshed ONLY on the UI thread
    int rows = 0, cols = 0;
    std::vector<CellView>    cells;
    std::vector<PaletteItem> palette;
    std::string turn_name, extra, result;
    int  turn = 0, winner = -1;
    bool over = false;

    // layout
    std::vector<Item> items;
    RECT banner{}, pal_label{}, score_rc{};
    int  cell = 0, client_h = 600;
};

// ------------------------------------------------------------------ setup helpers
std::vector<PlayerKind> kinds_for(const GameWin& g) {
    std::vector<PlayerKind> k = { PlayerKind::Human, PlayerKind::Random };
    if (g.smart) k.push_back(PlayerKind::Smart);      // only games that have a minimax player
    return k;
}

const char* kind_label(PlayerKind k) {
    return k == PlayerKind::Human ? "HUMAN" : (k == PlayerKind::Random ? "RANDOM" : "SMART AI");
}

std::string default_name(const GameWin& g, int p, PlayerKind k) {
    const std::string& l = g.label[p];
    return k == PlayerKind::Human ? "Player " + l : (k == PlayerKind::Random ? "Random " + l : "Smart AI " + l);
}

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

RECT card_rect(int p)  { return box(MARGIN, 112 + p * 170, CLIENT_W - 2 * MARGIN, 154); }
RECT name_rect(int p)  { RECT c = card_rect(p); return box(c.left + 18, c.top + 44, 524, 40); }
RECT kind_rect(int p, int k, int n) {
    RECT c = card_rect(p);
    int bw = (524 - (n - 1) * 12) / n;
    return box(c.left + 18 + k * (bw + 12), c.top + 98, bw, 42);
}
RECT start_rect() { return box((CLIENT_W - 220) / 2, 458, 220, 48); }

// ------------------------------------------------------------------ worker thread
struct AiJob {
    std::shared_ptr<GameAdapter> game;               // keeps that game object alive even if the window restarts/closes
    HWND hwnd;
    std::shared_ptr<std::atomic<bool>> alive;
    int epoch;
};

DWORD WINAPI ai_thread(LPVOID p) {
    std::unique_ptr<AiJob> job(static_cast<AiJob*>(p));
    DWORD t0 = GetTickCount();
    bool ok = false;
    try { ok = job->game->computer_move(); } catch (...) {}
    DWORD dt = GetTickCount() - t0;
    if (dt < 450) Sleep(450 - dt);                    // so the player can see the computer "thinking"
    if (job->alive->load())
        PostMessageA(job->hwnd, WM_AI_DONE, ok ? 1 : 0, static_cast<LPARAM>(job->epoch));
    return 0;
}

// ------------------------------------------------------------------ layout
void add_top_buttons(GameWin& g, bool in_game) {
    const int widths[4] = { 100, 150, 130, 100 };
    int xs[4], x = MARGIN + 16;
    for (int i = 0; i < 4; ++i) { xs[i] = x; x += widths[i] + 16; }
    g.items.push_back({ box(xs[0], 62, widths[0], 38), ID_MENU });
    if (in_game) {
        g.items.push_back({ box(xs[1], 62, widths[1], 38), ID_RESTART });
        g.items.push_back({ box(xs[2], 62, widths[2], 38), ID_SETUP });
    }
    g.items.push_back({ box(xs[3], 62, widths[3], 38), ID_HELP });
}

void layout_game(GameWin& g) {
    g.items.clear();
    add_top_buttons(g, true);

    g.banner = box(MARGIN, 112, CLIENT_W - 2 * MARGIN, 70);

    int by = 198;
    int max_h = !g.palette.empty() ? 270 : (g.rows >= 6 ? 380 : 340);   // leave room for tiles / tall boards
    int cw  = (max_h - (g.rows - 1) * GAP) / g.rows;
    int cw2 = ((CLIENT_W - 2 * MARGIN) - (g.cols - 1) * GAP) / g.cols;
    g.cell = std::min(96, std::min(cw, cw2));
    int bw = g.cols * g.cell + (g.cols - 1) * GAP;
    int bh = g.rows * g.cell + (g.rows - 1) * GAP;
    int bx = (CLIENT_W - bw) / 2;
    for (int r = 0; r < g.rows; ++r)
        for (int c = 0; c < g.cols; ++c)
            g.items.push_back({ box(bx + c * (g.cell + GAP), by + r * (g.cell + GAP), g.cell, g.cell),
                                ID_CELL + r * g.cols + c });
    int y = by + bh;

    if (!g.palette.empty()) {                         // number / letter tiles
        y += 14;
        g.pal_label = box(MARGIN, y, CLIENT_W - 2 * MARGIN, 24);
        y += 30;
        int n = static_cast<int>(g.palette.size());
        int per_row = (n <= 10) ? n : 13;
        int tile = (n <= 10) ? 48 : 36;
        int gap  = (n <= 10) ? 8 : 6;
        int prow = (n + per_row - 1) / per_row;
        for (int i = 0; i < n; ++i) {
            int r = i / per_row, c = i % per_row;
            int in_row = std::min(per_row, n - r * per_row);
            int rw = in_row * tile + (in_row - 1) * gap;
            int sx = (CLIENT_W - rw) / 2;
            g.items.push_back({ box(sx + c * (tile + gap), y + r * (tile + gap), tile, tile), ID_PAL + i });
        }
        y += prow * tile + (prow - 1) * gap;
    }

    y += 18;
    g.score_rc = box(MARGIN, y, CLIENT_W - 2 * MARGIN, 54);
    g.client_h = y + 54 + 18;
}

void layout_setup(GameWin& g) {                       // client size stays the one computed by layout_game
    g.items.clear();
    add_top_buttons(g, false);
    int n = static_cast<int>(kinds_for(g).size());
    for (int p = 0; p < 2; ++p) {
        g.items.push_back({ name_rect(p), ID_NAME + p });
        for (int k = 0; k < n; ++k) g.items.push_back({ kind_rect(p, k, n), ID_KIND + p * 10 + k });
    }
    g.items.push_back({ start_rect(), ID_START });
}

// ------------------------------------------------------------------ game state
// Reads the whole game once and stores it (the painting code only reads this copy).
void refresh(GameWin& g) {
    GameAdapter& a = *g.game;
    g.rows = a.rows();  g.cols = a.cols();
    g.cells   = a.cells();
    g.palette = a.palette();
    g.turn = a.turn();  g.turn_name = a.turn_name();
    g.extra = a.extra_status();
    g.over = a.is_over();  g.winner = a.winner();  g.result = a.result_text();

    if (g.selected >= static_cast<int>(g.palette.size()) ||
        (g.selected >= 0 && !g.palette[g.selected].enabled))
        g.selected = -1;

    if (g.over && !g.counted) {                       // count each finished game once
        g.counted = true;
        if (g.winner == 0) g.scores[0]++;
        else if (g.winner == 1) g.scores[2]++;
        else g.scores[1]++;
    }
    if (g.hwnd) InvalidateRect(g.hwnd, nullptr, FALSE);
}

// If the next player is a computer, let it think on another thread so the window never freezes.
void maybe_start_ai(GameWin& g) {
    if (g.setup || g.over || !g.game->computer_to_move()) return;
    g.thinking = true;
    auto* job = new AiJob{ g.game, g.hwnd, g.alive, g.epoch };
    HANDLE h = CreateThread(nullptr, 0, ai_thread, job, 0, nullptr);
    if (!h) { delete job; g.thinking = false; g.hint = "COULD NOT START THE COMPUTER"; return; }
    CloseHandle(h);
    if (g.hwnd) InvalidateRect(g.hwnd, nullptr, FALSE);
}

// Starts a brand-new game with the players chosen on the setup screen.
void begin_game(GameWin& g) {
    g.epoch++;                                        // answers of old computer threads are ignored from now on
    g.game = g.factory();                             // a fresh game object: the old one may still be used by a thread
    g.game->start(g.spec[0], g.spec[1]);              // board + players + GameEngine
    g.setup = false;  g.help = false;  g.counted = false;
    g.selected = -1;  g.thinking = false;  g.hint.clear();
    g.warning = g.game->warning();
    for (int i = 0; i < 2; ++i)
        g.pname[i] = g.spec[i].name.empty() ? "Player " + g.label[i] : g.spec[i].name;
    refresh(g);
    layout_game(g);
    maybe_start_ai(g);
}

void enter_setup(GameWin& g) {
    g.epoch++;  g.thinking = false;  g.setup = true;  g.help = false;  g.focus = 0;
    layout_setup(g);
    InvalidateRect(g.hwnd, nullptr, FALSE);
}

void start_from_setup(GameWin& g) {
    for (int p = 0; p < 2; ++p) {
        g.spec[p].name = trim(g.spec[p].name);
        if (g.spec[p].name.empty()) g.spec[p].name = default_name(g, p, g.spec[p].kind);
    }
    g.scores[0] = g.scores[1] = g.scores[2] = 0;      // new players = new scoreboard
    begin_game(g);
}

bool clickable(const GameWin& g, int id) {
    if (g.help || g.setup) return true;               // help closes on any click; setup items are always active
    if (id < ID_CELL) return true;                    // top buttons
    if (g.thinking || g.over) return false;
    if (id >= ID_PAL) {
        size_t i = static_cast<size_t>(id - ID_PAL);
        return i < g.palette.size() && g.palette[i].enabled;
    }
    size_t i = static_cast<size_t>(id - ID_CELL);
    if (i >= g.cells.size()) return false;
    if (g.column_drop) return g.cells[i % g.cols].kind == CellKind::Empty;   // the column still has room
    return g.cells[i].kind == CellKind::Empty;
}

int item_at(const GameWin& g, int x, int y) {
    POINT p = { x, y };
    for (const Item& it : g.items)
        if (PtInRect(&it.rc, p)) return it.id;
    return 0;
}

void on_click(GameWin& g, int id) {
    if (g.help) { g.help = false; InvalidateRect(g.hwnd, nullptr, FALSE); return; }
    if (id == 0) return;
    if (id == ID_MENU) { DestroyWindow(g.hwnd); return; }
    if (id == ID_HELP) { g.help = true; InvalidateRect(g.hwnd, nullptr, FALSE); return; }

    // ---------------- setup screen ----------------
    if (g.setup) {
        if (id == ID_START) { start_from_setup(g); return; }
        if (id >= ID_NAME && id < ID_NAME + 2) { g.focus = id - ID_NAME; }
        else if (id >= ID_KIND && id < ID_KIND + 20) {
            int p = (id - ID_KIND) / 10, k = (id - ID_KIND) % 10;
            auto kinds = kinds_for(g);
            if (k < static_cast<int>(kinds.size())) {
                g.spec[p].kind = kinds[k];
                if (!g.edited[p]) g.spec[p].name = default_name(g, p, kinds[k]);   // keep the default name in step
            }
        }
        InvalidateRect(g.hwnd, nullptr, FALSE);
        return;
    }

    // ---------------- game screen ----------------
    if (id == ID_RESTART) { begin_game(g); return; }
    if (id == ID_SETUP)   { enter_setup(g); return; }
    if (g.thinking || g.over) return;                 // the computer is playing / game finished

    if (id >= ID_PAL && id < ID_NAME) {               // palette tile
        size_t i = static_cast<size_t>(id - ID_PAL);
        if (i < g.palette.size() && g.palette[i].enabled) g.selected = static_cast<int>(i);
        InvalidateRect(g.hwnd, nullptr, FALSE);
        return;
    }

    // ---- a board cell (the part that mirrors the doctor's example) ----
    size_t idx = static_cast<size_t>(id - ID_CELL);
    if (id < ID_CELL || idx >= g.cells.size() || g.cells[idx].kind == CellKind::Void) return;
    int row = static_cast<int>(idx) / g.cols, col = static_cast<int>(idx) % g.cols;

    auto complain = [&](const char* msg) {
        g.hint = msg;
        MessageBeep(MB_OK);
        InvalidateRect(g.hwnd, nullptr, FALSE);
    };
    if (g.column_drop) {                              // Four in a row: the click picks the column
        if (g.cells[static_cast<size_t>(col)].kind != CellKind::Empty) { complain("COLUMN IS FULL"); return; }
        row = 0;
    } else if (g.cells[idx].kind != CellKind::Empty) {
        complain("CELL ALREADY TAKEN");
        return;
    }
    if (!g.palette.empty() && g.selected < 0) { complain("PICK FROM THE TILES FIRST"); return; }

    if (!g.game->play(row, col, g.selected)) {        // GameEngine::submit_move refused it
        complain("INVALID MOVE");
        return;
    }
    g.hint.clear();
    g.selected = -1;
    refresh(g);
    maybe_start_ai(g);                                // computer's turn (if any)
}

// ------------------------------------------------------------------ painting
void draw_button(HDC dc, const RECT& r, const std::string& label, bool hot) {
    pixel_box(dc, r, hot ? PANEL_HI : PANEL, hot ? CYAN : EDGE, 4);
    text(dc, label, r, 16, TEXT);
}

void paint_top(HDC dc, const GameWin& g) {
    for (const Item& it : g.items) {
        if (it.id >= ID_CELL || it.id == ID_START) continue;
        const char* lbl = it.id == ID_MENU ? "MENU" : it.id == ID_RESTART ? "RESTART" : it.id == ID_SETUP ? "SETUP" : "HELP";
        draw_button(dc, it.rc, lbl, g.hover == it.id);
    }
}

void paint_setup(HDC dc, const GameWin& g) {
    text(dc, "WHO IS PLAYING?", box(MARGIN, 44, CLIENT_W - 2 * MARGIN, 14), 8, DIM);
    paint_top(dc, g);

    auto kinds = kinds_for(g);
    int n = static_cast<int>(kinds.size());
    const UINT left = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP;
    for (int p = 0; p < 2; ++p) {
        COLORREF pc = player_color(p);
        RECT c = card_rect(p);
        pixel_box(dc, c, PANEL, pc, 5);
        text(dc, "PLAYER " + upper(g.label[p]), box(c.left + 18, c.top + 10, 400, 26), 16, pc, left);

        RECT nr = name_rect(p);
        bool foc = (g.focus == p);
        pixel_box(dc, nr, BG, foc ? YELLOW : EDGE, 3);
        RECT tr = box(nr.left + 12, nr.top, nr.right - nr.left - 24, nr.bottom - nr.top);
        if (g.spec[p].name.empty() && !foc) text(dc, "TYPE A NAME", tr, 16, DIM, left);
        else text(dc, g.spec[p].name + ((foc && g.tick % 2 == 0) ? "_" : " "), tr, 16, TEXT, left);

        for (int k = 0; k < n; ++k) {
            RECT kr = kind_rect(p, k, n);
            bool sel = (g.spec[p].kind == kinds[k]);
            bool hot = (g.hover == ID_KIND + p * 10 + k);
            pixel_box(dc, kr, sel ? pc : (hot ? PANEL_HI : PANEL), sel ? pc : (hot ? CYAN : EDGE), 3);
            text(dc, kind_label(kinds[k]), kr, 16, sel ? SHADOW : TEXT);
        }
    }

    RECT sr = start_rect();
    bool hot = (g.hover == ID_START);
    pixel_box(dc, sr, hot ? lighten(GREEN, 25) : GREEN, YELLOW, 5);
    text(dc, "START", sr, 24, SHADOW);
    text(dc, "TIP: CHOOSE HUMAN FOR YOURSELF AND AN AI FOR THE COMPUTER", box(MARGIN, 520, CLIENT_W - 2 * MARGIN, 14), 8, DIM);
}

void paint_game(HDC dc, const RECT&, const GameWin& g) {
    std::string mode = std::string(kind_label(g.spec[0].kind)) + " VS " + kind_label(g.spec[1].kind);
    text(dc, "MODE: " + mode, box(MARGIN, 44, CLIENT_W - 2 * MARGIN, 14), 8, DIM);
    paint_top(dc, g);

    // ---- banner ----
    {
        COLORREF accent, tcol;
        std::string line1;
        if (g.over) {
            COLORREF w = (g.winner < 0) ? YELLOW : player_color(g.winner);
            accent = (g.tick % 2 == 0) ? w : TEXT;  tcol = w;                // flashing frame
            line1 = upper(g.result);
        } else if (g.thinking) {
            int d = g.tick % 4;
            accent = YELLOW;  tcol = YELLOW;
            line1 = "CPU THINKING" + std::string(d, '.') + std::string(3 - d, ' ');
        } else {
            accent = player_color(g.turn);  tcol = accent;
            line1 = "TURN: " + upper(g.turn_name);
        }
        pixel_box(dc, g.banner, PANEL, accent, 5);
        text(dc, line1, box(g.banner.left, g.banner.top + 8, g.banner.right - g.banner.left, 26), 16, tcol);

        std::string line2;
        COLORREF c2 = DIM;
        if (!g.hint.empty())                    { line2 = g.hint;    c2 = RED; }
        else if (!g.warning.empty() && !g.over) { line2 = g.warning; c2 = RED; }
        else                                    { line2 = g.extra;   c2 = YELLOW; }
        if (!line2.empty())
            text(dc, line2, box(g.banner.left, g.banner.top + 38, g.banner.right - g.banner.left, 26), 16, c2);
    }

    // ---- board ----
    int mark_px = std::max(16, (static_cast<int>(g.cell * 0.55) / 8) * 8);
    for (const Item& it : g.items) {
        if (it.id < ID_CELL || it.id >= ID_PAL) continue;
        size_t i = static_cast<size_t>(it.id - ID_CELL);
        if (i >= g.cells.size()) continue;
        const CellView& cv = g.cells[i];
        if (cv.kind == CellKind::Void) continue;

        bool hot;
        if (g.column_drop)                                   // the whole column lights up
            hot = g.hover >= ID_CELL && g.hover < ID_PAL &&
                  (g.hover - ID_CELL) % g.cols == static_cast<int>(i) % g.cols;
        else
            hot = (g.hover == it.id) && clickable(g, it.id);
        pixel_box(dc, it.rc, hot ? PANEL_HI : PANEL, hot ? CYAN : EDGE, 5);
        if (cv.text.empty()) continue;

        COLORREF col = DIM;
        switch (cv.kind) {
        case CellKind::Mark1:   col = CYAN;   break;
        case CellKind::Mark2:   col = PINK;   break;
        case CellKind::Neutral: col = YELLOW; break;
        default: break;
        }
        shadow_text(dc, cv.text, it.rc, mark_px, col, 3);
    }

    // ---- palette ----
    if (!g.palette.empty()) {
        text(dc, g.pal_title, g.pal_label, 16, DIM);
        int tile_px = (g.palette.size() <= 10) ? 24 : 16;
        for (const Item& it : g.items) {
            if (it.id < ID_PAL || it.id >= ID_NAME) continue;
            size_t i = static_cast<size_t>(it.id - ID_PAL);
            if (i >= g.palette.size()) continue;
            const PaletteItem& p = g.palette[i];
            bool sel = (static_cast<int>(i) == g.selected);
            bool hot = (g.hover == it.id) && p.enabled;
            COLORREF face = sel ? YELLOW : (!p.enabled ? RGB(34, 22, 66) : (hot ? PANEL_HI : PANEL));
            COLORREF edge = sel ? YELLOW : (!p.enabled ? RGB(52, 38, 96) : (hot ? CYAN : EDGE));
            pixel_box(dc, it.rc, face, edge, 4);
            text(dc, p.label, it.rc, tile_px, sel ? SHADOW : (p.enabled ? TEXT : RGB(88, 76, 130)));
        }
    }

    // ---- scoreboard (player names + wins / draws) ----
    {
        const int bw = 176;
        COLORREF cols3[3] = { CYAN, YELLOW, PINK };
        for (int i = 0; i < 3; ++i) {
            RECT r = box(g.score_rc.left + i * (bw + 16), g.score_rc.top, bw, g.score_rc.bottom - g.score_rc.top);
            pixel_box(dc, r, PANEL, cols3[i], 4);
            std::string nm = (i == 1) ? "DRAWS" : upper(g.pname[i == 0 ? 0 : 1]);
            if (nm.size() > NAME_MAX) nm.resize(NAME_MAX);
            text(dc, nm, box(r.left, r.top + 8, bw, 12), 8, cols3[i]);
            text(dc, std::to_string(g.scores[i]), box(r.left, r.top + 22, bw, 24), 16, TEXT);
        }
    }
}

void paint(HDC dc, const RECT& rc, const GameWin& g) {
    fill(dc, rc, BG);
    stars(dc, rc.right, rc.bottom);
    shadow_text(dc, upper(g.title), box(MARGIN, 10, CLIENT_W - 2 * MARGIN, 32), 24, YELLOW);

    if (g.setup) paint_setup(dc, g);
    else         paint_game(dc, rc, g);

    // ---- help overlay (both screens) ----
    if (g.help) {
        RECT p = box(MARGIN, 112, CLIENT_W - 2 * MARGIN, g.client_h - 112 - 24);
        pixel_box(dc, p, PANEL, YELLOW, 6);
        text(dc, "HOW TO PLAY", box(p.left, p.top + 14, p.right - p.left, 24), 16, YELLOW);
        RECT t = box(p.left + 22, p.top + 56, p.right - p.left - 44, p.bottom - p.top - 100);
        text(dc, g.rules, t, 16, TEXT, DT_LEFT | DT_WORDBREAK);
        text(dc, "CLICK ANYWHERE TO CLOSE", box(p.left, p.bottom - 30, p.right - p.left, 14), 8, DIM);
    }
}

// ------------------------------------------------------------------ window procedure
LRESULT CALLBACK GameProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTA*>(lp);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        static_cast<GameWin*>(cs->lpCreateParams)->hwnd = hwnd;
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    GameWin* g = reinterpret_cast<GameWin*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    if (!g) return DefWindowProcA(hwnd, msg, wp, lp);

    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, TIMER_TICK, 350, nullptr);
        return 0;

    case WM_ERASEBKGND:
        return 1;                                     // we paint everything (double buffered)

    case WM_PAINT:
        paint_buffered(hwnd, [&](HDC dc, const RECT& rc) { paint(dc, rc, *g); });
        return 0;

    case WM_MOUSEMOVE: {
        if (!g->tracking) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            g->tracking = true;
        }
        int id = item_at(*g, LOWORD(lp), HIWORD(lp));
        if (id != 0 && !clickable(*g, id)) id = 0;
        if (id != g->hover) { g->hover = id; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;
    }
    case WM_MOUSELEAVE:
        g->tracking = false;
        g->hover = 0;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && g->hover != 0) { SetCursor(LoadCursorA(nullptr, IDC_HAND)); return TRUE; }
        break;

    case WM_LBUTTONDOWN:
        on_click(*g, item_at(*g, LOWORD(lp), HIWORD(lp)));
        return 0;

    case WM_KEYDOWN:
        if (wp == VK_F1) { g->help = !g->help; InvalidateRect(hwnd, nullptr, FALSE); }
        else if (wp == VK_ESCAPE && g->help) { g->help = false; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;

    case WM_CHAR:
        if (g->help) return 0;
        if (g->setup) {                                // typing a player's name
            int p = g->focus;
            if (wp == '\r') { start_from_setup(*g); return 0; }
            if (wp == '\t') { g->focus = (p + 1) % 2; }
            else if (p >= 0) {
                std::string& nm = g->spec[p].name;
                if (wp == '\b') { if (!nm.empty()) nm.pop_back(); g->edited[p] = true; }
                else if (wp >= 32 && wp < 127 && nm.size() < NAME_MAX) { nm.push_back(static_cast<char>(wp)); g->edited[p] = true; }
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (!g->thinking && !g->over) {                // type a letter / digit to pick a palette tile
            std::string key(1, static_cast<char>(std::toupper(static_cast<int>(wp))));
            for (size_t i = 0; i < g->palette.size(); ++i)
                if (g->palette[i].enabled && g->palette[i].label == key) {
                    g->selected = static_cast<int>(i);
                    g->hint.clear();
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
        }
        return 0;

    case WM_TIMER:
        g->tick++;
        if (g->setup) InvalidateRect(hwnd, nullptr, FALSE);                      // blinking cursor
        else if (g->thinking || g->over) InvalidateRect(hwnd, &g->banner, FALSE); // dots / winner flash
        return 0;

    case WM_AI_DONE:                                   // a worker finished: read the new board
        if (static_cast<int>(lp) != g->epoch) return 0;   // it belonged to a game that was restarted: ignore
        g->thinking = false;
        refresh(*g);
        if (wp == 0) { g->hint = "COMPUTER HAS NO MOVE"; InvalidateRect(hwnd, nullptr, FALSE); }
        else maybe_start_ai(*g);                       // computer vs computer: next one
        return 0;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        g->alive->store(false);                        // tells running workers not to post to us
        KillTimer(hwnd, TIMER_TICK);
        if (g->launcher) { ShowWindow(g->launcher, SW_SHOW); SetForegroundWindow(g->launcher); }
        return 0;

    case WM_NCDESTROY:
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, 0);
        delete g;
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

} // namespace

// ============================================================================
void register_game_window_class(HINSTANCE hInst) {
    WNDCLASSEXA wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = GameProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorA(nullptr, IDC_ARROW);
    wc.hIcon         = LoadIconA(nullptr, IDI_APPLICATION);
    wc.lpszClassName = "FcaiPixelGame";
    RegisterClassExA(&wc);
}

void open_game_window(HINSTANCE hInst, HWND launcher, std::shared_ptr<GameAdapter> (*create)()) {
    auto* g = new GameWin;
    g->factory  = create;
    g->launcher = launcher;
    g->game     = create();
    g->title      = g->game->title();
    g->rules      = g->game->rules();
    g->pal_title  = g->game->palette_title();
    g->smart      = g->game->has_smart_ai();
    g->column_drop = g->game->column_drop();
    g->label[0]   = g->game->mark_label(0);
    g->label[1]   = g->game->mark_label(1);

    // default choice on the setup screen: a human against the best the game offers
    g->spec[0].kind = PlayerKind::Human;
    g->spec[1].kind = g->smart ? PlayerKind::Smart : PlayerKind::Random;
    g->spec[0].name = default_name(*g, 0, g->spec[0].kind);
    g->spec[1].name = default_name(*g, 1, g->spec[1].kind);

    // start once, only to learn the board size / palette -> the window size
    g->game->start(g->spec[0], g->spec[1]);
    refresh(*g);
    layout_game(*g);
    g->setup = true;
    layout_setup(*g);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = { 0, 0, CLIENT_W, g->client_h };
    AdjustWindowRect(&r, style, FALSE);
    int w = r.right - r.left, h = r.bottom - r.top;
    int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);

    HWND hwnd = CreateWindowExA(0, "FcaiPixelGame", g->title.c_str(), style,
                                (sx - w) / 2, std::max(0, (sy - h) / 2), w, h,
                                nullptr, nullptr, hInst, g);
    if (!hwnd) return;
    if (launcher) ShowWindow(launcher, SW_HIDE);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
