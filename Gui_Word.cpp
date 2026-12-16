#include "Gui_EngineAdapter.h"
#include "wordTic_Tac_toe.h"
#include <fstream>

namespace {
// Word X-O: the player's symbol is just a tag ('1' / '2'); the LETTER is the symbol of the Move.
class WordGui : public EngineAdapter<char> {
public:
    std::string title() const override { return "Word XO"; }
    std::string rules() const override {
        return "Pick a letter (click it or press its key), then click an empty cell. Whoever makes a valid "
               "three-letter word in a row, column or diagonal (read in either direction) wins. "
               "Words come from dic.txt.";
    }
    bool        has_smart_ai() const override { return true; }
    std::string mark_label(int p) const override { return p == 0 ? "1" : "2"; }
    std::string palette_title() const override { return "PICK A LETTER, THEN A CELL"; }
    std::string warning() const override {
        std::ifstream f("dic.txt");
        return f ? "" : "dic.txt NOT FOUND NEXT TO EXE";
    }

    std::vector<PaletteItem> palette() const override {
        std::vector<PaletteItem> items;
        for (char c = 'A'; c <= 'Z'; ++c) items.push_back({ std::string(1, c), !is_over() });
        return items;
    }

    bool play(int row, int col, int choice) override {
        if (choice < 0 || choice > 25) return false;
        return EngineAdapter<char>::play(row, col, choice);
    }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override { return std::make_shared<WordXOBoard>(); }
    char symbol_of(int p) const override { return p == 0 ? '1' : '2'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return std::make_shared<WordXOMinimaxPlayer>(n, symbol_of(p));
    }
    bgf::Move<char> make_move(int row, int col, int choice) const override {
        return bgf::Move<char>(row, col, static_cast<char>('A' + choice));
    }
    CellView view_of(const char& v, int, int) const override {
        if (v == ' ' || v == '\0') return { "", CellKind::Empty };
        return { std::string(1, v), CellKind::Neutral };               // letters have no owner colour
    }
};
}
std::shared_ptr<GameAdapter> create_word_game() { return std::make_shared<WordGui>(); }
