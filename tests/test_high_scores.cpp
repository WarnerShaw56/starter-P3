#include "high_scores.h"
#include "tiny_test.h"

#include <cstdint>
#include <cstdio>
#include <fstream>

static const std::string path = "test_high_scores.data";

TEST(a_first_run_can_create_the_table_and_save_a_score_for_the_next_run) {
    HighScores first;
    CHECK(first.load(path));
    CHECK_EQ(first.count(), 0);
    CHECK(first.add(700));
    CHECK(first.save(path));

    HighScores second;
    CHECK(second.load(path));
    CHECK_EQ(second.count(), 1);
    CHECK_EQ(second.at(0), 700);
    CHECK_EQ(std::remove(path.c_str()), 0);
}

TEST(an_empty_table_has_no_ranks_and_refuses_negative_scores) {
    HighScores scores;
    CHECK(!scores.add(-1));
    CHECK_EQ(scores.count(), 0);
    CHECK_EQ(scores.at(-1), -1);
    CHECK_EQ(scores.at(0), -1);
    CHECK(scores.add(0));
    CHECK_EQ(scores.at(0), 0);
}

TEST(only_the_best_five_scores_survive_and_ties_keep_their_places) {
    HighScores scores;
    const int input[] = {80, 40, 60, 80, 10, 100};
    for (int score : input) {
        CHECK(scores.add(score));
    }
    CHECK(!scores.add(20));
    CHECK(!scores.add(40));
    CHECK_EQ(scores.count(), 5);
    const int expected[] = {100, 80, 80, 60, 40};
    for (int i = 0; i < 5; ++i) {
        CHECK_EQ(scores.at(i), expected[i]);
    }
    CHECK_EQ(scores.at(5), -1);
}

TEST(loading_skips_invalid_lines_without_losing_the_next_score) {
    std::ofstream out(path, std::ios::binary);
    CHECK(out.is_open());
    out << "-5\nabc\n123xyz\n2147483648\n99999999999\n\n25\r\n90" << '\0' << "1\n";
    out << std::string(100000, '0') << "1234\n2147483647\n10";
    out.close();
    CHECK(out.good());

    HighScores scores;
    CHECK(scores.load(path));
    CHECK_EQ(scores.count(), 3);
    CHECK_EQ(scores.at(0), INT32_MAX);
    CHECK_EQ(scores.at(1), 25);
    CHECK_EQ(scores.at(2), 10);
    CHECK_EQ(std::remove(path.c_str()), 0);
}

TEST(loading_reads_past_five_lines_and_replaces_the_old_table) {
    std::ofstream out(path);
    CHECK(out.is_open());
    for (int i = 0; i < 5000; ++i) {
        out << i << '\n';
    }
    out.close();
    CHECK(out.good());

    HighScores scores;
    scores.add(9000);
    CHECK(scores.load(path));
    CHECK_EQ(scores.count(), 5);
    CHECK_EQ(scores.at(0), 4999);
    CHECK_EQ(scores.at(4), 4995);
    CHECK_EQ(std::remove(path.c_str()), 0);
}

TEST(scores_survive_a_round_trip_and_an_empty_file_clears_the_table) {
    HighScores original;
    original.add(13);
    original.add(28);
    CHECK(original.save(path));
    HighScores loaded;
    CHECK(loaded.load(path));
    CHECK_EQ(loaded.count(), 2);
    CHECK_EQ(loaded.at(0), 28);
    CHECK_EQ(loaded.at(1), 13);
    HighScores empty;
    CHECK(empty.save(path));
    CHECK(loaded.load(path));
    CHECK_EQ(loaded.count(), 0);
    CHECK_EQ(std::remove(path.c_str()), 0);
}

TEST(a_failed_write_keeps_the_old_file_and_a_failed_read_keeps_the_table) {
    HighScores scores;
    scores.add(100);
    CHECK(scores.save(path));
    const std::string temp = path + ".tmp";
    CHECK(scores.save(temp));
    scores.add(300);
    CHECK(!scores.save(path));
    CHECK(!scores.load(path + "/invalid"));
    CHECK_EQ(scores.at(0), 300);

    HighScores previous;
    CHECK(previous.load(path));
    CHECK_EQ(previous.at(0), 100);
    CHECK_EQ(std::remove(temp.c_str()), 0);
    CHECK_EQ(std::remove(path.c_str()), 0);
}

TEST(a_table_at_the_read_limit_is_accepted_and_one_more_byte_preserves_the_old_table) {
    // A sparse, mostly empty-on-disk file exercises the exact byte boundary.
    const int limit = 32 * 1024 * 1024;
    std::ofstream out(path, std::ios::binary);
    CHECK(out.is_open());
    out << "850\n";
    out.seekp(limit - 4);
    out << "\n901";
    out.close();
    CHECK(out.good());

    HighScores scores;
    CHECK(scores.load(path));
    CHECK_EQ(scores.count(), 2);
    CHECK_EQ(scores.at(0), 901);
    CHECK_EQ(scores.at(1), 850);

    std::ofstream extra(path, std::ios::binary | std::ios::app);
    extra << "2";
    extra.close();
    CHECK(extra.good());
    scores.add(1200);
    CHECK(!scores.load(path));
    CHECK_EQ(scores.count(), 3);
    CHECK_EQ(scores.at(0), 1200);
    CHECK_EQ(scores.at(1), 901);
    CHECK_EQ(scores.at(2), 850);
    CHECK_EQ(std::remove(path.c_str()), 0);
}

int main() {
    return tiny_test::run_all();
}
