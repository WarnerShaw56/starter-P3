#ifndef COURSE_CONSOLE_H
#define COURSE_CONSOLE_H

#include "game.h"
#include "high_scores.h"

namespace console {

Action action_for(int key);
void draw(const Game &game, const HighScores &scores, bool can_save);

} // namespace console

#endif // COURSE_CONSOLE_H
