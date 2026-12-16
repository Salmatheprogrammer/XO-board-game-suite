#include "Gui_EngineAdapter.h"
#include "Numerical_Tic-Tac-Toe.h"

namespace {
// Numerical X-O is a GameEngine<int>: the "symbol" of a Move is the NUMBER placed.
// The players' symbols are 1 = ODD and 0 = EVEN (the same constants NumericalConsoleUI uses).
class NumericalGui : public EngineAdapter<int> {
public:
    std::string title() const override { return "Numerical XO"; }
    std::string rules() const override {
        return "The ODD player uses 1, 3, 5, 7, 9 and the EVEN player uses 2, 4, 6, 8. Each number can be "
               "used only once. Pick a number, then click an empty cell. The first player who makes a row, "
               "column or diagonal that adds up to 15 wins. (The computer plays randomly.)";
    }
    bool        has_smart_ai() const override { return false; }
    std::string mark_label(int p) const override { return p == 0 ? "ODD" : "EVEN"; }
    std::string palette_title() const override { return "PICK A NUMBER, THEN A CELL"; }

    std::vector<PaletteItem> palette() const override {
        bool used[10] = {};
        auto m = engine_->get_board().get_display_matrix();
        for (const auto& row : m)
            for (int v : row)
                if (v >= 1 && v <= 9) used[v] = true;

        const bool wantOdd = (turn() == 0);
        std::vector<PaletteItem> items;
        for (int n = 1; n <= 9; ++n) {
            bool ok = !is_over() && !used[n] && ((n % 2 == 1) == wantOdd);
            items.push_back({ std::to_string(n), ok });
        }
        return items;
    }

    bool play(int row, int col, int choice) override {
        if (choice < 0 || choice > 8) return false;
        int n = choice + 1;
        if ((n % 2 == 1) != (turn() == 0)) return false;       // wrong parity for this player
        return EngineAdapter<int>::play(row, col, choice);
    }

protected:
    std::shared_ptr<bgf::Board<int>> make_board() override { return std::make_shared<NumericalBoard>(); }
    int symbol_of(int p) const override { return p == 0 ? 1 : 0; }      // ODD = 1, EVEN = 0
    std::shared_ptr<bgf::Player<int>> make_computer(int p, const std::string& n) override {
        return make_random(p, n);
    }
    bgf::Move<int> make_move(int row, int col, int choice) const override {
        return bgf::Move<int>(row, col, choice + 1);                    // palette index 0..8 -> number 1..9
    }
    CellView view_of(const int& v, int, int) const override {
        if (v == 0) return { "", CellKind::Empty };
        return { std::to_string(v), (v % 2 == 1) ? CellKind::Mark1 : CellKind::Mark2 };
    }
};
}
std::shared_ptr<GameAdapter> create_numerical_game() { return std::make_shared<NumericalGui>(); }
