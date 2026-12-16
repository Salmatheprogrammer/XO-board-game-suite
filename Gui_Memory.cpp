#include "Gui_EngineAdapter.h"
#include "MemoryBoard.h"

namespace {
class MemoryGui : public EngineAdapter<char> {
public:
    std::string title() const override { return "Memory XO"; }
    std::string rules() const override {
        return "Like X-O, but every mark you place is HIDDEN (shown as ?). Remember who played where! "
               "Clicking a taken cell does not cost you your turn. First to make three in a row wins, "
               "then the whole board is revealed. (No smart AI here, the computer plays randomly.)";
    }
    bool        has_smart_ai() const override { return false; }
    std::string mark_label(int p) const override { return p == 0 ? "X" : "O"; }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override { return std::make_shared<MemoryBoard>(); }
    char symbol_of(int p) const override { return p == 0 ? 'X' : 'O'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return make_random(p, n);
    }
    // While playing: the framework's display matrix ('#'). When the game is over: the real board.
    std::vector<std::vector<char>> matrix_to_show() const override {
        if (is_over()) return engine_->get_board().get_board_matrix();
        return engine_->get_board().get_display_matrix();
    }
    CellView view_of(const char& v, int, int) const override { return mark_view(v); }
};
}
std::shared_ptr<GameAdapter> create_memory_game() { return std::make_shared<MemoryGui>(); }
