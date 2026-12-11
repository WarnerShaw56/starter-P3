#ifndef COURSE_BOARD_H
#define COURSE_BOARD_H

#include "piece.h"

class Board {
public:
    // Positive dimensions with a product that fits in an int.
    Board(int width = 10, int height = 20);
    Board(const Board &other);
    Board &operator=(const Board &other);
    ~Board();

    int width() const { return width_; }
    int height() const { return height_; }
    bool in_bounds(int row, int col) const;
    int cell(int row, int col) const; // Outside = -1, empty = 0, occupied = a Kind.
    bool fits(const Piece &piece) const;
    bool lock(const Piece &piece);
    int clear_full_rows();

private:
    int width_;
    int height_;
    int *cells_;
};

#endif // COURSE_BOARD_H
