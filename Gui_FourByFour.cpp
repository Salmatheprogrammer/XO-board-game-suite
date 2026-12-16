#include "Gui_EngineAdapter.h"
#include "four_by_four.h"
#include <random>

namespace {
// FourboardMinimaxPlayer searches the WHOLE game tree (no alpha-beta, no depth limit).
// On an almost empty 4x4 board that never finishes (16! positions), so while more than 10 cells are
// free this GUI player just plays a random free cell, and then hands over to the real minimax.
// The given class itself is not touched.
class GuiFourboardAI : public FourboardMinimaxPlayer {
public:
    using FourboardMinimaxPlayer::FourboardMinimaxPlayer;

    std::optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* b = get_board_ptr();
        if (!b) return std::nullopt;
        if (16 - b->get_n_moves() > 10) {
            auto moves = b->get_valid_moves(symbol);
            if (moves.empty()) return std::nullopt;
            static std::mt19937 rng{ std::random_device{}() };
            std::uniform_int_distribution<size_t> pick(0, moves.size() - 1);
            return moves[pick(rng)];
        }
        return FourboardMinimaxPlayer::choose_move();
    }
};

class FourByFourGui : public EngineAdapter<char> {
public:
    std::string title() const override { return "4x4 XO"; }
    std::string rules() const override {
        return "X-O on a 4x4 board. The first player to place FOUR marks in a row, column or diagonal wins. "
               "If all 16 cells are full with no winner, it is a draw.";
    }
    bool        has_smart_ai() const override { return true; }
    std::string mark_label(int p) const override { return p == 0 ? "X" : "O"; }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override { return std::make_shared<Fourboard>(); }
    char symbol_of(int p) const override { return p == 0 ? 'X' : 'O'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return std::make_shared<GuiFourboardAI>(n, symbol_of(p));
    }
    CellView view_of(const char& v, int, int) const override { return mark_view(v); }
};
}
std::shared_ptr<GameAdapter> create_four_by_four_game() { return std::make_shared<FourByFourGui>(); }
