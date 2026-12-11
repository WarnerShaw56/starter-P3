#ifndef COURSE_PIECE_H
#define COURSE_PIECE_H

// Zero is reserved for empty cells on the board.
enum class Kind { I = 1, O, T, S, Z, J, L };

struct Cell {
    int row;
    int col;
};

class Piece {
public:
    Piece(Kind kind = Kind::I, int row = 0, int col = 0);

    Kind kind() const { return kind_; }
    int row() const { return row_; }
    int col() const { return col_; }
    int rotation() const { return rotation_; }
    int side() const;
    Cell cell(int index) const; // Absolute position of one of the four cells, indexed 0..3.

    void move(int d_row, int d_col);
    void rotate_cw();
    void rotate_ccw();

private:
    Kind kind_;
    int row_;
    int col_;
    int rotation_;
};

#endif // COURSE_PIECE_H
