#include "score.h"
#include "tiny_test.h"

#include <cstdint>

TEST(a_new_game_starts_at_level_one_and_falls_twice_per_second) {
    const Score score;
    CHECK_EQ(score.points(), 0);
    CHECK_EQ(score.rows(), 0);
    CHECK_EQ(score.level(), 1);
    CHECK_EQ(score.fall_ms(), 500.0);
}

TEST(each_clear_awards_its_own_value_at_the_level_before_the_clear) {
    const int expected[] = {100, 300, 500, 800};
    for (int count = 1; count <= 4; ++count) {
        Score score;
        score.add_rows(count);
        CHECK_EQ(score.points(), expected[count - 1]);
        CHECK_EQ(score.rows(), count);
    }
}

TEST(zero_or_impossible_row_counts_do_not_change_the_score) {
    Score score;
    score.add_rows(2);
    score.add_rows(0);
    score.add_rows(-1);
    score.add_rows(5);
    CHECK_EQ(score.points(), 300);
    CHECK_EQ(score.rows(), 2);
}

TEST(a_clear_across_a_level_boundary_only_speeds_up_the_next_piece) {
    Score score;
    score.add_rows(4);
    score.add_rows(4);
    score.add_rows(1);
    CHECK_EQ(score.level(), 1);
    score.add_rows(3);
    CHECK_EQ(score.rows(), 12);
    CHECK_EQ(score.points(), 2200);
    CHECK_EQ(score.level(), 2);
    const double interval = score.fall_ms();
    CHECK(interval < 500.0);
    score.add_rows(4);
    score.add_rows(4);
    CHECK_EQ(score.points(), 5400);
    CHECK_EQ(score.level(), 3);
    CHECK(score.fall_ms() < interval);
}

TEST(an_extremely_long_game_cannot_wrap_the_saved_score_below_zero) {
    Score score;
    for (int i = 0; i < 5000; ++i) score.add_rows(4);
    CHECK_EQ(score.points(), INT32_MAX);
    CHECK_EQ(score.rows(), 20000);
    CHECK(score.fall_ms() > 0);
}

int main() {
    return tiny_test::run_all();
}
