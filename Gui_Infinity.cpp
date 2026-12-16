#include "Gui_EngineAdapter.h"
#include "infinity_Tic_Tac_Toe.h"

namespace {
class InfinityGui : public EngineAdapter<char> {
public:
    std::string title() const override { return "Infinity XO"; }
    std::string rules() const override {
        return "Like X-O, but it never ends in a draw: when the 7th mark is placed without a win, "
               "the OLDEST mark on the board disappears. First player to make three in a row wins. "
               "(This game has no smart AI, the computer plays randomly.)";
    }
    bool        has_smart_ai() const override { return false; }
    std::string mark_label(int p) const override { return p == 0 ? "X" : "O"; }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override { return std::make_shared<InfinityXOBoard>(); }
    char symbol_of(int p) const override { return p == 0 ? 'X' : 'O'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return make_random(p, n);
    }
    CellView view_of(const char& v, int, int) const override { return mark_view(v); }
};
}
std::shared_ptr<GameAdapter> create_infinity_game() { return std::make_shared<InfinityGui>(); }
