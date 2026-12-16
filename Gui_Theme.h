#pragma once
// ============================================================================
//  Gui_Theme.h  -  colours, pixel font and small drawing helpers (Win32 / GDI)
//  Included ONLY by the two Win32 files (Gui_Main.cpp, Gui_GameWindow.cpp).
//  windows.h always comes first, before any game header, so there is no clash.
// ============================================================================
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <map>
#include <string>

namespace theme {

// ---------- palette (dark arcade) ----------
constexpr COLORREF BG       = RGB(27, 16, 51);
constexpr COLORREF PANEL    = RGB(44, 29, 88);
constexpr COLORREF PANEL_HI = RGB(70, 47, 136);
constexpr COLORREF EDGE     = RGB(108, 80, 214);
constexpr COLORREF SHADOW   = RGB(10, 6, 22);
constexpr COLORREF TEXT     = RGB(238, 234, 255);
constexpr COLORREF DIM      = RGB(150, 136, 196);
constexpr COLORREF CYAN     = RGB(45, 226, 230);    // player 1
constexpr COLORREF PINK     = RGB(255, 60, 142);    // player 2
constexpr COLORREF YELLOW   = RGB(249, 248, 113);   // titles / draw / neutral marks
constexpr COLORREF GREEN    = RGB(80, 250, 160);
constexpr COLORREF RED      = RGB(255, 110, 110);

inline COLORREF player_color(int p) { return p == 0 ? CYAN : (p == 1 ? PINK : YELLOW); }

inline std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

inline COLORREF lighten(COLORREF c, int d) {
    auto cl = [](int v) { return std::max(0, std::min(255, v)); };
    return RGB(cl(GetRValue(c) + d), cl(GetGValue(c) + d), cl(GetBValue(c) + d));
}

// ---------- fonts ----------
inline std::string exe_dir() {
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    std::string p(buf, n);
    size_t pos = p.find_last_of("\\/");
    return pos == std::string::npos ? "." : p.substr(0, pos);
}

inline bool& pixel_font_loaded() { static bool v = false; return v; }

// Loads PressStart2P-Regular.ttf (next to the .exe) for this process only.
// If the file is missing we silently fall back to Consolas.
inline void load_pixel_font() {
    std::string path = exe_dir() + "\\PressStart2P-Regular.ttf";
    pixel_font_loaded() = AddFontResourceExA(path.c_str(), FR_PRIVATE, nullptr) > 0;
}

// Cached font of a given pixel height. Press Start 2P looks crispest at multiples of 8.
inline HFONT font(int px) {
    static std::map<int, HFONT> cache;
    auto it = cache.find(px);
    if (it != cache.end()) return it->second;
    bool pix = pixel_font_loaded();
    HFONT f = CreateFontA(-px, 0, 0, 0, pix ? FW_NORMAL : FW_BOLD, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          NONANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN,
                          pix ? "Press Start 2P" : "Consolas");
    cache[px] = f;
    return f;
}

// ---------- drawing helpers ----------
inline RECT box(int x, int y, int w, int h) { RECT r = { x, y, x + w, y + h }; return r; }

inline void fill(HDC dc, const RECT& r, COLORREF c) {
    SetDCBrushColor(dc, c);
    FillRect(dc, &r, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

// Chunky "pixel" box: hard drop-shadow + 4px border + flat face + 1 light line on top.
inline void pixel_box(HDC dc, const RECT& r, COLORREF face, COLORREF edge, int depth = 5) {
    RECT s = r; OffsetRect(&s, depth, depth); fill(dc, s, SHADOW);
    fill(dc, r, edge);
    RECT in = r; InflateRect(&in, -4, -4); fill(dc, in, face);
    RECT hl = { in.left, in.top, in.right, in.top + 2 }; fill(dc, hl, lighten(face, 18));
}

inline void text(HDC dc, const std::string& s, RECT r, int px, COLORREF c,
                 UINT fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP) {
    SelectObject(dc, font(px));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, c);
    DrawTextA(dc, s.c_str(), -1, &r, fmt | DT_NOPREFIX);
}

inline void shadow_text(HDC dc, const std::string& s, RECT r, int px, COLORREF c, int off = 3,
                        UINT fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP) {
    RECT sh = r; OffsetRect(&sh, off, off);
    text(dc, s, sh, px, SHADOW, fmt);
    text(dc, s, r, px, c, fmt);
}

// A fixed pseudo-random star field (same every repaint, so it never flickers).
inline void stars(HDC dc, int w, int h) {
    unsigned s = 12345u;
    for (int i = 0; i < 70; ++i) {
        s = s * 1103515245u + 12345u; int x = static_cast<int>((s >> 8) % static_cast<unsigned>(w));
        s = s * 1103515245u + 12345u; int y = static_cast<int>((s >> 8) % static_cast<unsigned>(h));
        int sz = (i % 6 == 0) ? 4 : 2;
        fill(dc, box(x, y, sz, sz), (i % 7 == 0) ? RGB(96, 76, 170) : RGB(52, 36, 100));
    }
}

// Double buffering: draw everything on an off-screen bitmap, then copy it once (no flicker).
template <class F>
void paint_buffered(HWND hwnd, F draw) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc; GetClientRect(hwnd, &rc);
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HGDIOBJ old = SelectObject(mem, bmp);
    draw(mem, rc);
    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(hwnd, &ps);
}

} // namespace theme
