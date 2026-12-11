#ifndef COURSE_CONSOLE_H
#define COURSE_CONSOLE_H

#include "game.h"
#include "high_scores.h"

namespace console {

Action action_for(int key);
void draw(const Game &game, const HighScores &scores, bool file_ok);

} // namespace console

#endif // COURSE_CONSOLE_H
