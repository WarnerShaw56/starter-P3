#ifndef COURSE_GAME_H
#define COURSE_GAME_H

#include "board.h"
#include "score.h"

enum class Phase { Playing, Paused, GameOver };
enum class Action { None, Left, Right, Rotate, SoftDrop, HardDrop, Pause, Restart, Quit };

// Tests can supply a predictable sequence without changing the game rules.
class PieceSource {
public:
    virtual ~PieceSource() {}
    virtual Kind draw();
};

class Game {
public:
    Game(PieceSource &source);

    const Board &board() const { return board_; }
    const Piece &piece() const { return piece_; }
    Kind next() const { return next_; }
    const Score &score() const { return score_; }
    Phase phase() const { return phase_; }
    Piece landing() const;

    void act(Action action);
    bool advance(int milliseconds); // True if gravity changed the screen.

private:
    PieceSource &source_; // Borrowed for the lifetime of the game.
    Board board_;
    Piece piece_;
    Kind next_;
    Score score_;
    Phase phase_;
    double elapsed_ms_;

    void spawn();
    bool try_move(int d_row, int d_col);
    void step_down();
    void settle();
};

#endif // COURSE_GAME_H
