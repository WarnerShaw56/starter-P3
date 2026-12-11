#include "game.h"
#include "tiny_test.h"

// Two chosen draws followed by squares keep every game reproducible.
class TestSource : public PieceSource {
public:
    TestSource(Kind first = Kind::O, Kind second = Kind::O) : first_(first), second_(second) {}

    Kind draw() {
        const Kind result = first_;
        first_ = second_;
        second_ = Kind::O;
        return result;
    }

private:
    Kind first_;
    Kind second_;
};

TEST(a_hard_drop_locks_the_current_piece_and_promotes_the_preview) {
    TestSource source(Kind::T, Kind::I);
    Game game(source);
    CHECK_EQ(game.phase(), Phase::Playing);
    CHECK_EQ(game.piece().kind(), Kind::T);
    CHECK_EQ(game.next(), Kind::I);
    game.advance(499);
    game.act(Action::HardDrop);
    CHECK_EQ(game.board().cell(19, 4), static_cast<int>(Kind::T));
    CHECK_EQ(game.piece().kind(), Kind::I);
    CHECK_EQ(game.piece().row(), -1);
    CHECK_EQ(game.piece().col(), 3);
    CHECK_EQ(game.next(), Kind::O);
    game.advance(1);
    CHECK_EQ(game.piece().row(), -1);
}

TEST(a_move_or_turn_through_the_left_wall_leaves_the_line_where_it_was) {
    TestSource source(Kind::I);
    Game game(source);
    game.act(Action::Rotate);
    CHECK_EQ(game.piece().rotation(), 0); // The vertical line would cross the top.
    game.act(Action::SoftDrop);
    game.act(Action::Rotate);
    for (int step = 0; step < 6; ++step) game.act(Action::Left);
    // The vertical line occupies column zero, two cells inside its rotation box.
    CHECK_EQ(game.piece().col(), -2);
    game.act(Action::Rotate);
    CHECK_EQ(game.piece().rotation(), 1);
    CHECK_EQ(game.piece().col(), -2);
    CHECK_EQ(game.piece().row(), 0);
    game.act(Action::Right);
    CHECK_EQ(game.piece().col(), -1);
}

TEST(gravity_moves_one_row_per_half_second_and_a_pause_freezes_play) {
    TestSource source;
    Game game(source);
    game.advance(499);
    CHECK_EQ(game.piece().row(), 0);
    game.advance(1);
    CHECK_EQ(game.piece().row(), 1);
    game.act(Action::Pause);
    CHECK_EQ(game.phase(), Phase::Paused);
    game.advance(2000);
    game.act(Action::Left);
    game.act(Action::HardDrop);
    CHECK_EQ(game.piece().row(), 1);
    CHECK_EQ(game.piece().col(), 4);
    CHECK_EQ(game.board().cell(19, 4), 0);
    game.act(Action::Pause);
    game.act(Action::None);
    CHECK_EQ(game.phase(), Phase::Playing);
    game.advance(500);
    CHECK_EQ(game.piece().row(), 2);
}

TEST(gravity_alone_can_lock_a_piece_and_promote_the_preview) {
    TestSource source(Kind::O, Kind::J);
    Game game(source);
    CHECK(!game.advance(0));
    CHECK(!game.advance(-10));
    CHECK(game.advance(9000));
    CHECK_EQ(game.piece().row(), 18);
    CHECK_EQ(game.board().cell(19, 4), 0);
    CHECK(game.advance(500));
    CHECK_EQ(game.board().cell(19, 4), static_cast<int>(Kind::O));
    CHECK_EQ(game.piece().kind(), Kind::J);
    CHECK_EQ(game.piece().row(), 0);
}

TEST(a_blocked_soft_drop_locks_the_square_and_spawns_another_at_the_top) {
    TestSource source;
    Game game(source);
    for (int i = 0; i < 18; ++i) game.act(Action::SoftDrop);
    CHECK_EQ(game.piece().row(), 18);
    game.act(Action::SoftDrop);
    CHECK_EQ(game.board().cell(18, 4), static_cast<int>(Kind::O));
    CHECK_EQ(game.piece().row(), 0);
    CHECK_EQ(game.piece().col(), 4);
}

// Five squares side by side fill the two bottom rows without editing the board.
static void fill_two_rows(Game &game) {
    for (int target = 0; target < 10; target += 2) {
        for (int col = 4; col > target; --col) game.act(Action::Left);
        for (int col = 4; col < target; ++col) game.act(Action::Right);
        game.act(Action::HardDrop);
    }
}

TEST(the_clear_that_reaches_ten_rows_still_scores_at_level_one) {
    TestSource source;
    Game game(source);
    for (int i = 0; i < 5; ++i) fill_two_rows(game);
    CHECK_EQ(game.score().rows(), 10);
    CHECK_EQ(game.score().points(), 1500);
    CHECK_EQ(game.score().level(), 2);
    CHECK_EQ(game.board().cell(19, 4), 0);
    fill_two_rows(game);
    CHECK_EQ(game.score().points(), 2100);
}

TEST(a_blocked_spawn_ends_play_until_restart_clears_the_well_and_score) {
    TestSource source;
    Game game(source);
    fill_two_rows(game);
    for (int i = 0; i < 9; ++i) game.act(Action::HardDrop);
    CHECK_EQ(game.phase(), Phase::Playing);
    game.act(Action::HardDrop);
    CHECK_EQ(game.phase(), Phase::GameOver);
    game.act(Action::Pause);
    game.act(Action::HardDrop);
    game.advance(1000);
    CHECK_EQ(game.phase(), Phase::GameOver);
    CHECK_EQ(game.board().cell(0, 4), static_cast<int>(Kind::O));
    CHECK_EQ(game.score().points(), 300);
    game.act(Action::Restart);
    CHECK_EQ(game.phase(), Phase::Playing);
    CHECK_EQ(game.board().cell(0, 4), 0);
    CHECK_EQ(game.board().cell(19, 4), 0);
    CHECK_EQ(game.score().points(), 0);
    CHECK_EQ(game.score().rows(), 0);
    CHECK_EQ(game.score().level(), 1);
}

int main() {
    return tiny_test::run_all();
}
