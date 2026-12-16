#include "Gui_EngineAdapter.h"
#include "Misere_Tic-Tac-Toe.h"

namespace {
class MisereGui : public EngineAdapter<char> {
public:
    std::string title() const override { return "Misere XO"; }
    std::string rules() const override {
        return "Reverse X-O! If YOU make three in a row (row, column or diagonal) you LOSE. "
               "Force your opponent to complete a line. If the board fills up with no line, it is a draw.";
    }
    bool        has_smart_ai() const override { return true; }
    std::string mark_label(int p) const override { return p == 0 ? "X" : "O"; }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override { return std::make_shared<misereBoard>(); }
    char symbol_of(int p) const override { return p == 0 ? 'X' : 'O'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return std::make_shared<misereMinimaxPlayer>(n, symbol_of(p));
    }
    CellView view_of(const char& v, int, int) const override { return mark_view(v); }
};
}
std::shared_ptr<GameAdapter> create_misere_game() { return std::make_shared<MisereGui>(); }
