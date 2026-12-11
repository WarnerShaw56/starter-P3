#include "board.h"
#include "piece.h"
#include "tiny_test.h"

TEST(a_new_board_is_empty_and_distinguishes_out_of_bounds_cells) {
    const Board board;
    CHECK_EQ(board.width(), 10);
    CHECK_EQ(board.height(), 20);
    for (int row = 0; row < board.height(); ++row) {
        for (int col = 0; col < board.width(); ++col) {
            CHECK(board.in_bounds(row, col));
            CHECK_EQ(board.cell(row, col), 0);
        }
    }
    CHECK(!board.in_bounds(-1, 0));
    CHECK(!board.in_bounds(0, -1));
    CHECK(!board.in_bounds(20, 0));
    CHECK(!board.in_bounds(0, 10));
    CHECK_EQ(board.cell(20, 0), -1);
    CHECK_EQ(board.cell(1, -1), -1);
}

TEST(a_piece_can_touch_each_edge_but_cannot_cross_it) {
    Board board(5, 7);
    CHECK(board.fits(Piece(Kind::O, 0, 0)));
    CHECK(board.fits(Piece(Kind::O, 5, 3)));
    CHECK(!board.fits(Piece(Kind::O, -1, 0)));
    CHECK(!board.fits(Piece(Kind::O, 0, -1)));
    CHECK(!board.fits(Piece(Kind::O, 0, 4)));
    CHECK(!board.fits(Piece(Kind::O, 6, 3)));
    CHECK(!board.lock(Piece(Kind::O, 5, 4)));
    CHECK_EQ(board.cell(5, 4), 0);
}

TEST(only_the_four_occupied_cells_of_a_rotated_piece_have_to_fit) {
    Board board(4, 4);
    Piece line(Kind::I, 0, -2);
    line.rotate_cw();
    CHECK(board.fits(line));
    CHECK(board.lock(line));
    for (int row = 0; row < 4; ++row) {
        CHECK_EQ(board.cell(row, 0), static_cast<int>(Kind::I));
        CHECK_EQ(board.cell(row, 1), 0);
    }
}

TEST(locking_marks_exactly_four_cells_and_refuses_even_a_partial_overlap) {
    Board board(5, 4);
    const Piece square(Kind::O, 2, 3);
    CHECK(board.lock(square));
    CHECK(!board.fits(square));
    const Piece overlap(Kind::O, 1, 2);
    CHECK(!board.fits(overlap));
    CHECK(!board.lock(overlap));
    for (int row = 0; row < board.height(); ++row) {
        for (int col = 0; col < board.width(); ++col) {
            const int expected = row >= 2 && col >= 3 ? static_cast<int>(Kind::O) : 0;
            CHECK_EQ(board.cell(row, col), expected);
        }
    }
}

TEST(an_incomplete_row_stays_in_place) {
    Board board(4, 5);
    CHECK(board.lock(Piece(Kind::T, 1, 0)));
    CHECK_EQ(board.clear_full_rows(), 0);
    CHECK_EQ(board.cell(1, 1), static_cast<int>(Kind::T));
    CHECK_EQ(board.cell(2, 2), static_cast<int>(Kind::T));
    CHECK_EQ(board.cell(2, 3), 0);
    CHECK_EQ(board.cell(3, 1), 0);
}

TEST(clearing_one_row_moves_only_the_rows_above_it) {
    Board board(4, 5);
    CHECK(board.lock(Piece(Kind::O, 0, 0)));
    CHECK(board.lock(Piece(Kind::I, 1, 0)));
    CHECK(board.lock(Piece(Kind::O, 3, 2)));
    CHECK_EQ(board.clear_full_rows(), 1);
    CHECK_EQ(board.cell(0, 0), 0);
    CHECK_EQ(board.cell(1, 0), static_cast<int>(Kind::O));
    CHECK_EQ(board.cell(2, 1), static_cast<int>(Kind::O));
    CHECK_EQ(board.cell(2, 2), 0);
    CHECK_EQ(board.cell(3, 2), static_cast<int>(Kind::O));
    CHECK_EQ(board.cell(4, 3), static_cast<int>(Kind::O));
}

TEST(two_adjacent_full_rows_clear_together_and_leave_two_empty_rows_at_the_top) {
    Board board(4, 4);
    CHECK(board.lock(Piece(Kind::T, 0, 0)));
    CHECK(board.lock(Piece(Kind::O, 2, 0)));
    CHECK(board.lock(Piece(Kind::O, 2, 2)));
    CHECK_EQ(board.clear_full_rows(), 2);
    for (int col = 0; col < board.width(); ++col) {
        CHECK_EQ(board.cell(0, col), 0);
        CHECK_EQ(board.cell(1, col), 0);
    }
    CHECK_EQ(board.cell(2, 1), static_cast<int>(Kind::T));
    CHECK_EQ(board.cell(3, 0), static_cast<int>(Kind::T));
    CHECK_EQ(board.clear_full_rows(), 0);
}

TEST(a_copy_can_be_changed_and_destroyed_without_affecting_the_original_board) {
    Board original(4, 5);
    CHECK(original.lock(Piece(Kind::O, 3, 0)));
    {
        Board copy = original;
        CHECK_EQ(copy.cell(4, 1), static_cast<int>(Kind::O));
        CHECK(copy.lock(Piece(Kind::O, 3, 2)));
        CHECK_EQ(copy.clear_full_rows(), 2);
        CHECK_EQ(copy.cell(4, 1), 0);
    }
    CHECK_EQ(original.cell(4, 1), static_cast<int>(Kind::O));
    CHECK_EQ(original.cell(4, 3), 0);
}

TEST(assignment_between_different_sizes_copies_the_board_independently) {
    Board source(6, 4);
    CHECK(source.lock(Piece(Kind::O, 2, 4)));
    Board target(2, 3);
    CHECK(target.lock(Piece(Kind::O)));
    target = source;
    CHECK_EQ(target.width(), 6);
    CHECK_EQ(target.height(), 4);
    CHECK_EQ(target.cell(3, 5), static_cast<int>(Kind::O));
    CHECK(target.lock(Piece(Kind::O)));
    CHECK_EQ(source.cell(0, 0), 0);
}

TEST(self_assignment_preserves_the_dimensions_and_locked_cells) {
    Board board(5, 3);
    CHECK(board.lock(Piece(Kind::O, 1, 3)));
    Board &alias = board;
    board = alias;
    CHECK_EQ(board.width(), 5);
    CHECK_EQ(board.height(), 3);
    CHECK_EQ(board.cell(2, 4), static_cast<int>(Kind::O));
    CHECK_EQ(board.cell(0, 0), 0);
}

static Board with_square(Board board) {
    CHECK(board.lock(Piece(Kind::O)));
    return board;
}

TEST(a_board_passed_and_returned_by_value_keeps_its_own_cells) {
    Board original(5, 4);
    CHECK(original.lock(Piece(Kind::O, 2, 3)));
    const Board result = with_square(original);
    CHECK_EQ(original.cell(0, 0), 0);
    CHECK_EQ(result.cell(0, 0), static_cast<int>(Kind::O));
    CHECK_EQ(result.cell(3, 4), static_cast<int>(Kind::O));
}

int main() {
    return tiny_test::run_all();
}
