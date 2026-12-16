#include "Gui_EngineAdapter.h"
#include "SUS_Game.h"

namespace {
class SusGui : public EngineAdapter<char> {
    std::shared_ptr<SUS_Game> sus_;   // typed pointer, only to read the scores

public:
    std::string title() const override { return "SUS"; }
    std::string rules() const override {
        return "Player 1 always places S and Player 2 always places U. Every time your move completes "
               "S-U-S in a row, column or diagonal you score a point. When the board is full, "
               "the player with more points wins.";
    }
    bool        has_smart_ai() const override { return true; }
    std::string mark_label(int p) const override { return p == 0 ? "S" : "U"; }
    std::string extra_status() const override {
        if (!sus_) return "";
        return "SCORE   S: " + std::to_string(sus_->get_score('S')) +
               "   U: "      + std::to_string(sus_->get_score('U'));
    }

protected:
    std::shared_ptr<bgf::Board<char>> make_board() override {
        sus_ = std::make_shared<SUS_Game>();
        sus_->set_player_symbols('S', 'U');          // same call as play_sus() in main.cpp
        return sus_;
    }
    char symbol_of(int p) const override { return p == 0 ? 'S' : 'U'; }
    std::shared_ptr<bgf::Player<char>> make_computer(int p, const std::string& n) override {
        return std::make_shared<SUSSmartAIPlayer>(n, symbol_of(p));
    }
    CellView view_of(const char& v, int, int) const override {
        if (v == 'S') return { "S", CellKind::Mark1 };
        if (v == 'U') return { "U", CellKind::Mark2 };
        return { "", CellKind::Empty };
    }
};
}
std::shared_ptr<GameAdapter> create_sus_game() { return std::make_shared<SusGui>(); }
