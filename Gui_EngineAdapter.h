#pragma once
// ============================================================================
//  Gui_EngineAdapter.h
//  Connects ONE game written with the bgf framework to the generic GUI.
//  It only uses the framework's public API, exactly like the doctor's XO GUI:
//      GameEngine::submit_move()   -> a human click
//      GameEngine::step_ai()       -> the computer's turn
//      Board::get_display_matrix() -> what to draw
//  No given class is modified.
// ============================================================================
#include "Gui_Adapter.h"
#include "BoardGame_Framework.h"
#include <array>

template <typename T>
class EngineAdapter : public GameAdapter {
protected:
    std::shared_ptr<bgf::Board<T>>                 board_;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players_;
    std::unique_ptr<bgf::GameEngine<T>>            engine_;

    // ---------- hooks every game fills in ----------
    virtual std::shared_ptr<bgf::Board<T>> make_board() = 0;
    virtual T   symbol_of(int player) const = 0;
    virtual std::shared_ptr<bgf::Player<T>> make_computer(int player, const std::string& name) = 0;
    virtual CellView view_of(const T& value, int row, int col) const = 0;

    // ---------- optional hooks ----------
    // Builds the Move for a click. Default: put the current player's symbol in the clicked cell.
    virtual bgf::Move<T> make_move(int row, int col, int /*choice*/) const {
        return bgf::Move<T>(row, col, symbol_of(turn()));
    }
    // Which matrix to draw (Memory X-O shows the real board only when the game is over).
    virtual std::vector<std::vector<T>> matrix_to_show() const {
        return engine_->get_board().get_display_matrix();
    }

    // ---------- helpers ----------
    std::shared_ptr<bgf::Player<T>> make_human(int player, const std::string& name) const {
        return std::make_shared<bgf::Player<T>>(name, symbol_of(player), bgf::PlayerType::HUMAN);
    }
    std::shared_ptr<bgf::Player<T>> make_random(int player, const std::string& name) const {
        return std::make_shared<bgf::RandomPlayer<T>>(name, symbol_of(player));
    }

public:
    // Same choices as the console menu: 1 Human, 2 Random computer, 3 Smart AI (if the game has one).
    std::shared_ptr<bgf::Player<T>> make_player(int player, const PlayerSpec& spec) {
        std::string name = spec.name.empty() ? "Player " + mark_label(player) : spec.name;
        if (spec.kind == PlayerKind::Human) return make_human(player, name);
        if (spec.kind == PlayerKind::Smart && has_smart_ai()) return make_computer(player, name);
        return make_random(player, name);
    }

    void start(const PlayerSpec& p1, const PlayerSpec& p2) override {
        board_      = make_board();
        players_[0] = make_player(0, p1);
        players_[1] = make_player(1, p2);
        engine_     = std::make_unique<bgf::GameEngine<T>>(board_, players_, nullptr);  // nullptr: the GUI draws, not a ConsoleUI
    }

    int rows() const override { return engine_->get_board().get_rows(); }
    int cols() const override { return engine_->get_board().get_columns(); }

    std::vector<CellView> cells() const override {
        auto m = matrix_to_show();
        std::vector<CellView> out;
        out.reserve(static_cast<size_t>(rows()) * cols());
        for (int r = 0; r < rows(); ++r)
            for (int c = 0; c < cols(); ++c)
                out.push_back(view_of(m[r][c], r, c));
        return out;
    }

    int turn() const override {
        return (&engine_->get_current_player() == players_[0].get()) ? 0 : 1;
    }
    std::string turn_name() const override { return engine_->get_current_player().get_name(); }
    bool        is_over()   const override { return engine_->get_status() != bgf::GameStatus::IN_PROGRESS; }
    std::string result_text() const override { return engine_->get_status_message(); }

    int winner() const override {
        switch (engine_->get_status()) {
        case bgf::GameStatus::WIN:  return turn();       // the player who just moved won
        case bgf::GameStatus::LOSE: return 1 - turn();   // the player who just moved lost
        default:                    return -1;           // draw or still playing
        }
    }

    bool computer_to_move() const override {
        return !is_over() && players_[turn()]->get_type() != bgf::PlayerType::HUMAN;
    }

    bool play(int row, int col, int choice) override {
        if (is_over() || computer_to_move()) return false;
        return engine_->submit_move(make_move(row, col, choice));
    }

    bool computer_move() override { return engine_->step_ai(); }
};
