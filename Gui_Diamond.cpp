#include "Gui_EngineAdapter.h"
#include "Diamond_Tic-Tac-Toe.h"

namespace {
class DiamondGui : public EngineAdapter<char> {
    std::shared_ptr<DiamondBoard> diamond_;   // typed pointer, only to ask inside_diamond()

public:
    std::string title() const override { return "Diamond XO"; }
    std::string rules() const override {
        return "Play only inside the diamond (25 cells of the 7x7 board). To win you need a line of THREE and a line "
               "of FOUR of your symbol, in two different directions, that share a cell. "
               "If all 25 cells are full with no winner, it is a draw.";
    }
    bool        has_smart_ai() const override { return true; }
    std::string mark_label(int p) const override { return p == 0 ? "X" : "O"; }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override {
        diamond_ = std::make_shared<DiamondBoard>();
        return diamond_;
    }
    char symbol_of(int p) const override { return p == 0 ? 'X' : 'O'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return std::make_shared<DiamondSimplePlayer>(n, symbol_of(p));
    }
    CellView view_of(const char& v, int r, int c) const override {
        if (!diamond_->inside_diamond(r, c)) return { "", CellKind::Void };   // corners are not drawn
        return mark_view(v);
    }
};
}
std::shared_ptr<GameAdapter> create_diamond_game() { return std::make_shared<DiamondGui>(); }
