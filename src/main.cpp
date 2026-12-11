#include "console.h"
#include "platform.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>

static const char *score_path = "highscores.txt";

static void play(Game &game, HighScores &scores, bool &can_save) {
    platform::RawMode raw;
    platform::show_cursor(false);
    platform::clear_screen();
    console::draw(game, scores, can_save);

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
        if (before != Phase::GameOver && (over || leaving)) {
            if (over || game.score().points() > 0) scores.add(game.score().points());
            if (can_save) can_save = scores.save(score_path);
        }
        if (action == Action::Quit) break;
        if (action == Action::Restart) game.act(action);
        if (changed || action != Action::None) console::draw(game, scores, can_save);
    }

    platform::show_cursor(true);
    platform::clear_screen();
}

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    PieceSource source;
    Game game(source);
    HighScores scores;
    bool can_save = scores.load(score_path);
    play(game, scores, can_save);
    std::printf("Final score: %d    Rows: %d    Level: %d\n",
                game.score().points(), game.score().rows(), game.score().level());
    if (!can_save) std::printf("High scores could not be saved.\n");
    return 0;
}
