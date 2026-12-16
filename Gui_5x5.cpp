#include "Gui_EngineAdapter.h"
#include "_5x5_Tic_Tac_Toe.h"

namespace {
class FiveByFiveGui : public EngineAdapter<char> {
public:
    std::string title() const override { return "5x5 XO"; }
    std::string rules() const override {
        return "X-O on a 5x5 board. The game ends after 24 moves. Every line of three in a row "
               "(row, column or diagonal) scores a point for its owner, and the player with more "
               "three-in-a-rows wins.";
    }
    bool        has_smart_ai() const override { return true; }
    std::string mark_label(int p) const override { return p == 0 ? "X" : "O"; }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override { return std::make_shared<_5x5XOBoard>(); }
    char symbol_of(int p) const override { return p == 0 ? 'X' : 'O'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return std::make_shared<_5x5XOMinimaxPlayer>(n, symbol_of(p));
    }
    CellView view_of(const char& v, int, int) const override { return mark_view(v); }
};
}
std::shared_ptr<GameAdapter> create_5x5_game() { return std::make_shared<FiveByFiveGui>(); }
