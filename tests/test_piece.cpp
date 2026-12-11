#include "piece.h"
#include "tiny_test.h"

// Compare occupied positions without prescribing the order of the four cells.
static bool covers(const Piece &piece, int row, int col) {
    for (int i = 0; i < 4; ++i) {
        const Cell cell = piece.cell(i);
        if (cell.row == row && cell.col == col) return true;
    }
    return false;
}

static void check_shape(const Piece &piece, int side, const char *pattern) {
    for (int r = 0; r < side; ++r) {
        for (int c = 0; c < side; ++c) {
            CHECK_EQ(covers(piece, piece.row() + r, piece.col() + c),
                     pattern[r * side + c] == '#');
        }
    }
}

TEST(a_new_piece_keeps_its_kind_and_position_and_starts_at_rotation_zero) {
    const Piece piece(Kind::L, 2, 5);
    CHECK_EQ(piece.kind(), Kind::L);
    CHECK_EQ(piece.row(), 2);
    CHECK_EQ(piece.col(), 5);
    CHECK_EQ(piece.rotation(), 0);
}

TEST(each_kind_starts_with_its_own_four_cells) {
    check_shape(Piece(Kind::I), 4, "...." "####" "...." "....");
    check_shape(Piece(Kind::O), 2, "##" "##");
    check_shape(Piece(Kind::T), 3, ".#." "###" "...");
    check_shape(Piece(Kind::S), 3, ".##" "##." "...");
    check_shape(Piece(Kind::Z), 3, "##." ".##" "...");
    check_shape(Piece(Kind::J), 3, "#.." "###" "...");
    check_shape(Piece(Kind::L), 3, "..#" "###" "...");
}

TEST(every_kind_has_four_distinct_cells_in_each_rotation_and_wraps_at_four) {
    const Kind kinds[] = {Kind::I, Kind::O, Kind::T, Kind::S, Kind::Z, Kind::J, Kind::L};
    for (Kind kind : kinds) {
        Piece piece(kind, 2, 5);
        for (int turn = 0; turn < 4; ++turn) {
            CHECK_EQ(piece.rotation(), turn);
            for (int i = 0; i < 4; ++i) {
                const Cell a = piece.cell(i);
                for (int j = 0; j < i; ++j) {
                    const Cell b = piece.cell(j);
                    CHECK(a.row != b.row || a.col != b.col);
                }
            }
            piece.rotate_cw();
        }
        CHECK_EQ(piece.rotation(), 0);
        const Piece original(kind, 2, 5);
        for (int i = 0; i < 4; ++i) {
            const Cell expected = original.cell(i);
            CHECK(covers(piece, expected.row, expected.col));
        }
    }
}

TEST(turning_clockwise_and_back_restores_the_shape_at_the_same_position) {
    Piece piece(Kind::T, 3, 6);
    piece.rotate_cw();
    check_shape(piece, 3, ".#." ".##" ".#.");
    piece.rotate_ccw();
    CHECK_EQ(piece.rotation(), 0);
    CHECK_EQ(piece.row(), 3);
    CHECK_EQ(piece.col(), 6);
    check_shape(piece, 3, ".#." "###" "...");
}

TEST(moving_a_turned_piece_translates_all_four_cells_without_turning_it) {
    Piece piece(Kind::I, 2, 5);
    piece.rotate_ccw();
    piece.move(3, -2);
    CHECK_EQ(piece.row(), 5);
    CHECK_EQ(piece.col(), 3);
    CHECK_EQ(piece.rotation(), 3);
    check_shape(piece, 4, ".#.." ".#.." ".#.." ".#..");
}

int main() {
    return tiny_test::run_all();
}
