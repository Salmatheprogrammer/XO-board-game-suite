#include "Gui_EngineAdapter.h"
#include "FourInARowBoard.h"

namespace {
class FourInARowGui : public EngineAdapter<char> {
public:
    std::string title() const override { return "Four in a Row"; }
    std::string rules() const override {
        return "Click a column to drop your piece: it falls to the lowest free cell. "
               "The first player to connect FOUR pieces in a row, column or diagonal wins. "
               "If the 42 cells fill up with no winner, it is a draw.";
    }
    bool        has_smart_ai() const override { return true; }
    bool        column_drop() const override { return true; }       // a click on any cell of a column plays that column
    std::string mark_label(int p) const override { return p == 0 ? "X" : "O"; }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override { return std::make_shared<FourInARowBoard>(); }
    char symbol_of(int p) const override { return p == 0 ? 'X' : 'O'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return std::make_shared<FourInARowAIPlayer>(n, symbol_of(p));
    }
    CellView view_of(const char& v, int, int) const override { return mark_view(v); }
};
}
std::shared_ptr<GameAdapter> create_four_in_a_row_game() { return std::make_shared<FourInARowGui>(); }
