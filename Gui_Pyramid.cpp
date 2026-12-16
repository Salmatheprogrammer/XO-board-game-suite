#include "Gui_EngineAdapter.h"
#include "Pyramid_xo.h"

namespace {
class PyramidGui : public EngineAdapter<char> {
public:
    std::string title() const override { return "Pyramid XO"; }
    std::string rules() const override {
        return "X-O on a pyramid-shaped board (9 cells: 1 on top, 3 in the middle, 5 at the bottom). "
               "Make three in a row - the middle row, the centre column, three side by side at the bottom, "
               "or a diagonal from the top - to win. If all 9 cells are full, it is a draw.";
    }
    bool        has_smart_ai() const override { return true; }
    std::string mark_label(int p) const override { return p == 0 ? "X" : "O"; }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override { return std::make_shared<PyramidBoard>(); }
    char symbol_of(int p) const override { return p == 0 ? 'X' : 'O'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return std::make_shared<PyramidMinimaxPlayer>(n, symbol_of(p));
    }
    CellView view_of(const char& v, int, int) const override {
        if (v == PyramidBoard::INVALID) return { "", CellKind::Void };     // cells outside the pyramid
        return mark_view(v);
    }
};
}
std::shared_ptr<GameAdapter> create_pyramid_game() { return std::make_shared<PyramidGui>(); }
