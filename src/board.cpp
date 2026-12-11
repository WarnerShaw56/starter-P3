#include "board.h"

#include <cassert>
#include <cstdint>

Board::Board(int width, int height) : width_(width), height_(height), cells_(nullptr) {
    assert(width > 0 && height > 0 && width <= INT32_MAX / height);
    cells_ = new int[width_ * height_]();
}

static int *copy_cells(const int *source, int count) {
    int *copy = new int[count];
    for (int i = 0; i < count; ++i) {
        copy[i] = source[i];
    }
    return copy;
}

Board::Board(const Board &other)
    : width_(other.width_), height_(other.height_),
      cells_(copy_cells(other.cells_, width_ * height_)) {}

Board &Board::operator=(const Board &other) {
    if (this == &other) return *this;

    int *fresh = copy_cells(other.cells_, other.width_ * other.height_);
    delete[] cells_;
    cells_ = fresh;
    width_ = other.width_;
    height_ = other.height_;
    return *this;
}

Board::~Board() {
    delete[] cells_;
}

bool Board::in_bounds(int row, int col) const {
    return row >= 0 && row < height_ && col >= 0 && col < width_;
}

int Board::cell(int row, int col) const {
    return in_bounds(row, col) ? cells_[row * width_ + col] : -1;
}

bool Board::fits(const Piece &piece) const {
    for (int i = 0; i < 4; ++i) {
        const Cell p = piece.cell(i);
        if (cell(p.row, p.col) != 0) return false;
    }
    return true;
}

bool Board::lock(const Piece &piece) {
    // Check all four first so a rejected lock cannot leave a partial piece.
    if (!fits(piece)) return false;
    for (int i = 0; i < 4; ++i) {
        const Cell p = piece.cell(i);
        cells_[p.row * width_ + p.col] = static_cast<int>(piece.kind());
    }
    return true;
}

int Board::clear_full_rows() {
    // Rows move only downwards. Writing below the current row preserves unread rows.
    int dest = height_ - 1;
    for (int row = height_ - 1; row >= 0; --row) {
        int col = 0;
        while (col < width_ && cell(row, col) != 0) ++col;
        if (col == width_) continue;

        if (dest != row) {
            for (int c = 0; c < width_; ++c) {
                cells_[dest * width_ + c] = cells_[row * width_ + c];
            }
        }
        --dest;
    }

    const int removed = dest + 1;
    for (int i = 0; i < removed * width_; ++i) {
        cells_[i] = 0;
    }
    return removed;
}
