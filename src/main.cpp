#include "console.h"
#include "platform.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>

static const char *score_path = "highscores.txt";

// Only scores from uncommitted rounds are merged. Equal scores from different
// rounds keep their places, and an already saved round is never counted twice.
static bool save_pending(HighScores &scores, HighScores &pending) {
    HighScores disk;
    if (!disk.load(score_path)) return false;
    for (int i = 0; i < pending.count(); ++i) {
        disk.add(pending.at(i));
    }
    scores = disk;
    if (!scores.save(score_path)) return false;
    pending = HighScores();
    return true;
}

static void play(Game &game, HighScores &scores, bool &file_ok) {
    HighScores pending;
    platform::RawMode raw;
    platform::show_cursor(false);
    platform::clear_screen();
    console::draw(game, scores, file_ok);

    constexpr int frame_ms = 10;
    while (true) {
        platform::sleep_ms(frame_ms);
        const Phase before = game.phase();
        const bool changed = game.advance(frame_ms);
        Action action = Action::None;
        if (platform::key_pressed()) {
            action = console::action_for(platform::read_key());
        }

        // Delay restart until both gravity and a possible drop have been accounted for.
        const bool leaving = action == Action::Quit || action == Action::Restart;
        if (!leaving) game.act(action);
        const bool over = game.phase() == Phase::GameOver;
        const bool finished = before != Phase::GameOver && (over || leaving);
        if (finished && (over || game.score().points() > 0)) {
            const int points = game.score().points();
            pending.add(points);
            scores.add(points);
        }
        if (finished || (leaving && !file_ok)) {
            file_ok = save_pending(scores, pending);
        }
        if (action == Action::Quit) break;
        if (action == Action::Restart) game.act(action);
        if (changed || action != Action::None) console::draw(game, scores, file_ok);
    }

    platform::show_cursor(true);
    platform::clear_screen();
}

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    PieceSource source;
    Game game(source);
    HighScores scores;
    bool file_ok = scores.load(score_path);
    play(game, scores, file_ok);
    std::printf("Final score: %d    Rows: %d    Level: %d\n",
                game.score().points(), game.score().rows(), game.score().level());
    if (!file_ok) std::printf("High scores could not be saved.\n");
    return 0;
}
