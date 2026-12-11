#include "console.h"

#include "platform.h"

#include <cstdio>

namespace console {

Action action_for(int key) {
    switch (key) {
        case 'a': case 'A': case platform::KEY_LEFT:  return Action::Left;
        case 'd': case 'D': case platform::KEY_RIGHT: return Action::Right;
        case 'w': case 'W': case platform::KEY_UP:    return Action::Rotate;
        case 's': case 'S': case platform::KEY_DOWN:  return Action::SoftDrop;
        case ' ': return Action::HardDrop;
        case 'p': case 'P': return Action::Pause;
        case 'r': case 'R': return Action::Restart;
        case 'q': case 'Q': case platform::KEY_ESC: case platform::KEY_END: return Action::Quit;
        default: return Action::None;
    }
}

static const char *reset = "\033[0m";
static const char *sea = "\033[1;36m";
static const char *muted = "\033[90m";
static const char *gold = "\033[1;33m";

static bool covers(const Piece &piece, int row, int col) {
    for (int i = 0; i < 4; ++i) {
        const Cell cell = piece.cell(i);
        if (cell.row == row && cell.col == col) return true;
    }
    return false;
}

static void draw_row(const Game &game, const Piece &landing, int row) {
    const bool active = game.phase() != Phase::GameOver;
    std::printf("  %s|%s", sea, reset);
    for (int col = 0; col < game.board().width(); ++col) {
        if (active && covers(game.piece(), row, col)) {
            std::printf("%s[]%s", gold, reset);
        } else if (game.board().cell(row, col) != 0) {
            std::printf("%s<>%s", sea, reset);
        } else if (active && covers(landing, row, col)) {
            std::printf("%s::%s", gold, reset);
        } else {
            std::printf("%s. %s", muted, reset);
        }
    }
    std::printf("%s|%s    ", sea, reset);
}

static void draw_stats(const Game &game, int line) {
    const Score &score = game.score();
    const Piece preview(game.next());
    if (line == 0) {
        const char names[] = "IOTSZJL";
        std::printf("Score   %-12d %sNext  %c%s", score.points(), sea,
                    names[static_cast<int>(game.next()) - 1], reset);
        return;
    }

    if (line == 1) std::printf("Rows    %-12d ", score.rows());
    if (line == 2) std::printf("Level   %-12d ", score.level());
    // Every unrotated kind fits into the first two rows of its box.
    std::printf("%s", gold);
    for (int col = 0; col < 4; ++col) {
        std::printf("%s", covers(preview, line - 1, col) ? "[]" : "  ");
    }
    std::printf("%s", reset);
}

static void draw_panel(const Game &game, const HighScores &scores, bool can_save, int row) {
    static const char *keys[] = {
        "A D      Move", "W        Rotate", "S        Soft drop", "Space    Hard drop",
        "P        Pause", "R        Restart", "Q / Esc  Quit"
    };
    if (row == 0) {
        if (game.phase() == Phase::Paused) {
            std::printf("%sPaused    /  P to resume%s", gold, reset);
        } else if (game.phase() == Phase::GameOver) {
            std::printf("%sGame Over    /  R to restart%s", gold, reset);
        } else {
            std::printf("%sPlaying%s", sea, reset);
        }
    } else if (row >= 2 && row <= 4) {
        draw_stats(game, row - 2);
    } else if (row == 6) {
        const int progress = game.score().rows() % 10;
        std::printf("%s", sea);
        for (int i = 0; i < 10; ++i) std::printf("%s", i < progress ? "=" : "-");
        std::printf("%s  %d rows to next level", reset, 10 - progress);
    } else if (row == 8) {
        std::printf("%sTop five             Controls%s", sea, reset);
    } else if (row >= 9 && row <= 15) {
        const int rank = row - 9;
        if (rank < scores.count()) {
            std::printf("%d.  %-17d", rank + 1, scores.at(rank));
        } else if (rank < 5) {
            std::printf("%d.  %-17s", rank + 1, "-");
        } else {
            std::printf("%21s", "");
        }
        std::printf("%s", keys[rank]);
    } else if (row == 17) {
        std::printf("Arrow keys also move and rotate");
    } else if (row == 19) {
        if (can_save) {
            std::printf("%s[]%s Falling   %s::%s Landing   %s<>%s Locked",
                        gold, reset, gold, reset, sea, reset);
        } else {
            std::printf("%sScores in memory only%s", gold, reset);
        }
    }
}

void draw(const Game &game, const HighScores &scores, bool can_save) {
    const Piece landing = game.landing();
    platform::cursor_home();
    std::printf("  %s+--------------------+    T I D E L I N E%s\033[K\n", sea, reset);
    for (int row = 0; row < game.board().height(); ++row) {
        draw_row(game, landing, row);
        draw_panel(game, scores, can_save, row);
        // Erase trailing text when the status or a score becomes shorter.
        std::printf("\033[K\n");
    }
    std::printf("  %s+--------------------+%s\033[K", sea, reset);
    std::fflush(stdout);
}

} // namespace console
