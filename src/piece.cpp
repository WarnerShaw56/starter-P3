#include "piece.h"

#include <cassert>

// Offsets from the top left of the rotation box, in Kind order.
static const Cell shapes[7][4] = {
    {{1, 0}, {1, 1}, {1, 2}, {1, 3}}, // I
    {{0, 0}, {0, 1}, {1, 0}, {1, 1}}, // O
    {{0, 1}, {1, 0}, {1, 1}, {1, 2}}, // T
    {{0, 1}, {0, 2}, {1, 0}, {1, 1}}, // S
    {{0, 0}, {0, 1}, {1, 1}, {1, 2}}, // Z
    {{0, 0}, {1, 0}, {1, 1}, {1, 2}}, // J
    {{0, 2}, {1, 0}, {1, 1}, {1, 2}}  // L
};

Piece::Piece(Kind kind, int row, int col)
    : kind_(kind), row_(row), col_(col), rotation_(0) {
    assert(kind >= Kind::I && kind <= Kind::L);
}

int Piece::side() const {
    if (kind_ == Kind::I) return 4;
    if (kind_ == Kind::O) return 2;
    return 3;
}

Cell Piece::cell(int index) const {
    assert(index >= 0 && index < 4);
    Cell result = shapes[static_cast<int>(kind_) - 1][index];
    // Rotate in the local box before translating to board coordinates.
    for (int turn = 0; turn < rotation_; ++turn) {
        const int old_row = result.row;
        result.row = result.col;
        result.col = side() - 1 - old_row;
    }
    result.row += row_;
    result.col += col_;
    return result;
}

void Piece::move(int d_row, int d_col) {
    row_ += d_row;
    col_ += d_col;
}

void Piece::rotate_cw() {
    rotation_ = (rotation_ + 1) % 4;
}

void Piece::rotate_ccw() {
    rotation_ = (rotation_ + 3) % 4;
}
