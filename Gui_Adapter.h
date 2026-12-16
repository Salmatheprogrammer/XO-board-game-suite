#pragma once
// ============================================================================
//  Gui_Adapter.h
//  The ONLY thing the Windows GUI knows about a game.
//
//  * No windows.h here  -> the game headers (which use "using namespace std")
//    can never clash with the Windows headers.
//  * No game header here -> the GUI code is 100% generic.
// ============================================================================
#include <memory>
#include <string>
#include <vector>

// What a single board cell looks like on screen.
enum class CellKind {
    Void,     // not part of the board (corners of the diamond) - not drawn
    Empty,    // free cell, can be clicked
    Mark1,    // belongs to player 1 (cyan)
    Mark2,    // belongs to player 2 (pink)
    Neutral,  // a mark with no owner (letters in Word X-O) (yellow)
    Hidden    // Memory X-O: something is there, but we don't show what
};

struct CellView {
    std::string text;
    CellKind    kind = CellKind::Empty;
};

// One tile of the "pick a number / pick a letter" strip.
struct PaletteItem {
    std::string label;
    bool        enabled = true;
};

// Who plays a seat: a human, the random computer, or the game's smart (minimax) player.
enum class PlayerKind { Human, Random, Smart };

struct PlayerSpec {
    std::string name;
    PlayerKind  kind = PlayerKind::Human;
};

class GameAdapter {
public:
    virtual ~GameAdapter() = default;

    // ---- fixed information about the game ----
    virtual std::string title() const = 0;
    virtual std::string rules() const = 0;                 // text of the HELP panel
    virtual bool        has_smart_ai() const = 0;          // false -> the "Smart AI" option is not offered
    virtual bool        column_drop() const { return false; } // Four-in-a-row: a click on a column drops a piece
    virtual std::string mark_label(int player) const = 0;  // "X", "O", "ODD", ...
    virtual std::string palette_title() const { return ""; }
    virtual std::string warning() const { return ""; }     // e.g. dic.txt not found

    // ---- life cycle ----
    virtual void start(const PlayerSpec& p1, const PlayerSpec& p2) = 0;   // create board + players + GameEngine

    // ---- what to draw (always read on the UI thread) ----
    virtual int  rows() const = 0;
    virtual int  cols() const = 0;
    virtual std::vector<CellView>    cells() const = 0;     // row-major order
    virtual std::vector<PaletteItem> palette() const { return {}; }
    virtual std::string extra_status() const { return ""; } // e.g. SUS score
    virtual int         turn() const = 0;                   // 0 = player 1, 1 = player 2
    virtual std::string turn_name() const = 0;
    virtual bool        is_over() const = 0;
    virtual int         winner() const = 0;                 // 0, 1, or -1 (draw / nobody)
    virtual std::string result_text() const = 0;

    // ---- input ----
    virtual bool computer_to_move() const = 0;
    virtual bool play(int row, int col, int choice) = 0;    // a human click (choice = palette index or -1)
    virtual bool computer_move() = 0;                       // the computer plays (runs on a worker thread)
};

// One line of the launcher menu.
struct GameEntry {
    const char* name;    // short name on the card
    const char* blurb;   // one line shown at the bottom when the mouse is over the card
    std::shared_ptr<GameAdapter> (*create)();
};

// Maps the usual characters to how they are drawn.
inline CellView mark_view(char ch) {
    switch (ch) {
    case ' ':
    case '\0': return { "",  CellKind::Empty };
    case 'X':  return { "X", CellKind::Mark1 };
    case 'O':  return { "O", CellKind::Mark2 };
    case '#':  return { "?", CellKind::Hidden };
    default:   return { std::string(1, ch), CellKind::Neutral };
    }
}
