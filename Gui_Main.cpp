// ============================================================================
//  Gui_Main.cpp  -  WinMain + the launcher (main menu) of the whole app.
//
//  To add a game:  1) write Gui_<Game>.cpp (copy any small one, e.g. Gui_Misere.cpp)
//                  2) declare its create_xxx_game() below
//                  3) add one line to registry()
//                  4) add the .cpp to CMakeLists.txt
// ============================================================================
#include "Gui_Theme.h"      // windows.h first
#include "Gui_Adapter.h"
#include "Gui_GameWindow.h"
#include <vector>

using namespace theme;

// one factory per game (each defined in its own Gui_<Game>.cpp)
std::shared_ptr<GameAdapter> create_numerical_game();
std::shared_ptr<GameAdapter> create_memory_game();
std::shared_ptr<GameAdapter> create_5x5_game();
std::shared_ptr<GameAdapter> create_word_game();
std::shared_ptr<GameAdapter> create_sus_game();
std::shared_ptr<GameAdapter> create_infinity_game();
std::shared_ptr<GameAdapter> create_diamond_game();
std::shared_ptr<GameAdapter> create_misere_game();
std::shared_ptr<GameAdapter> create_four_in_a_row_game();
std::shared_ptr<GameAdapter> create_four_by_four_game();
std::shared_ptr<GameAdapter> create_pyramid_game();

namespace {

const std::vector<GameEntry>& registry() {
    static const std::vector<GameEntry> games = {      // same order as the console menu
        { "SUS",         "Make S-U-S lines to score points. Highest score wins.",           create_sus_game },
        { "FOUR IN ROW", "Drop pieces in columns and connect four in a row.",               create_four_in_a_row_game },
        { "5X5 XO",      "Big board, 24 moves: most three-in-a-rows wins.",                 create_5x5_game },
        { "WORD XO",     "Place letters and spell a 3-letter word to win.",                 create_word_game },
        { "MISERE XO",   "Reverse X-O: whoever makes three in a row LOSES.",                create_misere_game },
        { "DIAMOND XO",  "A diamond board: you need a line of 3 AND a line of 4.",          create_diamond_game },
        { "4X4 XO",      "X-O on a 4x4 board: you need FOUR in a row.",                     create_four_by_four_game },
        { "PYRAMID XO",  "X-O on a pyramid-shaped board with 9 cells.",                     create_pyramid_game },
        { "NUMERIC XO",  "Odd vs even numbers: make a line that adds up to 15.",            create_numerical_game },
        { "MEMORY XO",   "X-O where every mark is hidden. Trust your memory!",              create_memory_game },
        { "INFINITY XO", "The oldest mark vanishes after the 7th move. Never a draw.",      create_infinity_game },
    };
    return games;
}

constexpr int W = 640, CARD_W = 192, CARD_H = 84, CARD_GAP = 12, PER_ROW = 3, TOP = 130;

struct Launcher {
    std::vector<RECT> cards;
    RECT footer{};
    int  client_h = 560;
    int  hover = -1;
    int  tick = 0;
    bool tracking = false;
};
Launcher L;
HINSTANCE g_inst = nullptr;

void build_layout() {
    int n = static_cast<int>(registry().size());
    int rows = (n + PER_ROW - 1) / PER_ROW;
    int x0 = (W - (PER_ROW * CARD_W + (PER_ROW - 1) * CARD_GAP)) / 2;
    L.cards.clear();
    for (int i = 0; i < n; ++i)
        L.cards.push_back(box(x0 + (i % PER_ROW) * (CARD_W + CARD_GAP),
                              TOP + (i / PER_ROW) * (CARD_H + CARD_GAP + 6), CARD_W, CARD_H));
    int y = TOP + rows * (CARD_H + CARD_GAP + 6) + 10;
    L.footer = box(x0, y, PER_ROW * CARD_W + (PER_ROW - 1) * CARD_GAP, 64);
    L.client_h = y + 64 + 24;
}

int card_at(int x, int y) {
    POINT p = { x, y };
    for (size_t i = 0; i < L.cards.size(); ++i)
        if (PtInRect(&L.cards[i], p)) return static_cast<int>(i);
    return -1;
}

void paint(HDC dc, const RECT& rc) {
    fill(dc, rc, BG);
    stars(dc, rc.right, rc.bottom);

    shadow_text(dc, "FCAI ARCADE", box(0, 22, W, 40), 32, YELLOW, 4);
    std::string sub = (L.tick % 2 == 0) ? "> PICK A GAME <" : "  PICK A GAME  ";
    text(dc, sub, box(0, 74, W, 20), 16, CYAN);
    text(dc, std::to_string(registry().size()) + " GAMES - HUMAN OR COMPUTER PLAYERS", box(0, 100, W, 14), 8, DIM);

    static const COLORREF accents[4] = { CYAN, PINK, YELLOW, GREEN };
    for (size_t i = 0; i < L.cards.size(); ++i) {
        bool hot = (static_cast<int>(i) == L.hover);
        RECT r = L.cards[i];
        if (hot) OffsetRect(&r, 0, -3);                          // card "jumps" a little
        COLORREF a = accents[i % 4];
        pixel_box(dc, r, hot ? PANEL_HI : PANEL, hot ? a : EDGE, 5);
        // small coloured bar on top of the card
        fill(dc, box(r.left + 4, r.top + 4, r.right - r.left - 8, 6), a);
        text(dc, registry()[i].name, box(r.left, r.top + 18, r.right - r.left, 28), 16, hot ? a : TEXT);
        text(dc, hot ? "PLAY >" : "1-2 PLAYERS", box(r.left, r.top + 54, r.right - r.left, 16), 8, hot ? a : DIM);
    }

    pixel_box(dc, L.footer, PANEL, EDGE, 5);
    std::string info = (L.hover >= 0) ? registry()[L.hover].blurb : "MOVE THE MOUSE OVER A GAME TO SEE HOW IT WORKS";
    RECT t = box(L.footer.left + 14, L.footer.top + 12, L.footer.right - L.footer.left - 28, L.footer.bottom - L.footer.top - 20);
    text(dc, info, t, 16, (L.hover >= 0) ? TEXT : DIM, DT_CENTER | DT_WORDBREAK);
}

LRESULT CALLBACK LauncherProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, 1, 500, nullptr);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paint_buffered(hwnd, [](HDC dc, const RECT& rc) { paint(dc, rc); });
        return 0;
    case WM_TIMER:
        L.tick++;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_MOUSEMOVE: {
        if (!L.tracking) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            L.tracking = true;
        }
        int i = card_at(LOWORD(lp), HIWORD(lp));
        if (i != L.hover) { L.hover = i; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;
    }
    case WM_MOUSELEAVE:
        L.tracking = false;
        L.hover = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && L.hover >= 0) { SetCursor(LoadCursorA(nullptr, IDC_HAND)); return TRUE; }
        break;
    case WM_LBUTTONDOWN: {
        int i = card_at(LOWORD(lp), HIWORD(lp));
        if (i >= 0) {
            L.hover = -1;
            open_game_window(g_inst, hwnd, registry()[i].create);
        }
        return 0;
    }
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    g_inst = hInstance;
    SetCurrentDirectoryA(exe_dir().c_str());     // so "dic.txt" is found next to the .exe
    load_pixel_font();
    register_game_window_class(hInstance);

    WNDCLASSEXA wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = LauncherProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursorA(nullptr, IDC_ARROW);
    wc.hIcon         = LoadIconA(nullptr, IDI_APPLICATION);
    wc.lpszClassName = "FcaiLauncher";
    RegisterClassExA(&wc);

    build_layout();
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = { 0, 0, W, L.client_h };
    AdjustWindowRect(&r, style, FALSE);
    int w = r.right - r.left, h = r.bottom - r.top;
    int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);

    HWND hwnd = CreateWindowExA(0, "FcaiLauncher", "FCAI Arcade - Board Games", style,
                                (sx - w) / 2, std::max(0, (sy - h) / 2), w, h,
                                nullptr, nullptr, hInstance, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
