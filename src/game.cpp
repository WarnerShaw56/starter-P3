#include "game.h"

#include <cstdlib>

Kind PieceSource::draw() {
    return static_cast<Kind>(1 + std::rand() % 7);
}

Game::Game(PieceSource &source)
    : source_(source), board_(), piece_(), next_(source.draw()), score_(),
      phase_(Phase::Playing), elapsed_ms_(0) {
    spawn();
}

void Game::spawn() {
    piece_ = Piece(next_);
    // I has a blank first row in its box. Put its occupied row at the top.
    piece_.move(next_ == Kind::I ? -1 : 0, (board_.width() - piece_.side()) / 2);
    next_ = source_.draw();
    elapsed_ms_ = 0;
    phase_ = board_.fits(piece_) ? Phase::Playing : Phase::GameOver;
}

bool Game::try_move(int d_row, int d_col) {
    Piece candidate = piece_;
    candidate.move(d_row, d_col);
    if (!board_.fits(candidate)) return false;
    piece_ = candidate;
    return true;
}

Piece Game::landing() const {
    Piece result = piece_;
    if (phase_ == Phase::GameOver) return result;
    do {
        result.move(1, 0);
    } while (board_.fits(result));
    result.move(-1, 0);
    return result;
}

void Game::settle() {
    board_.lock(piece_);
    score_.add_rows(board_.clear_full_rows());
    spawn();
}

void Game::step_down() {
    if (!try_move(1, 0)) settle();
}

void Game::act(Action action) {
    if (action == Action::Restart) {
        board_ = Board();
        score_ = Score();
        next_ = source_.draw();
        spawn();
        return;
    }
    if (phase_ == Phase::GameOver) return;
    if (action == Action::Pause) {
        phase_ = phase_ == Phase::Playing ? Phase::Paused : Phase::Playing;
        return;
    }
    if (phase_ == Phase::Paused) return;

    switch (action) {
        case Action::Left:
            try_move(0, -1);
            break;
        case Action::Right:
            try_move(0, 1);
            break;
        case Action::Rotate: {
            Piece candidate = piece_;
            candidate.rotate_cw();
            if (board_.fits(candidate)) piece_ = candidate;
            break;
        }
        case Action::SoftDrop:
            step_down();
            break;
        case Action::HardDrop:
            piece_ = landing();
            settle();
            break;
        default:
            break;
    }
}

bool Game::advance(int milliseconds) {
    if (phase_ != Phase::Playing || milliseconds <= 0) return false;

    elapsed_ms_ += milliseconds;
    const double interval = score_.fall_ms();
    if (elapsed_ms_ < interval) return false;

    // A spawn resets elapsed_ms_, so a new piece always gets a fresh interval.
    while (elapsed_ms_ >= interval) {
        elapsed_ms_ -= interval;
        step_down();
    }
    return true;
}
