#include "score.h"

#include <cstdint>

Score::Score() : points_(0), rows_(0) {}

double Score::fall_ms() const {
    // Half a second at level one, with a shorter interval at every new level.
    return 5000.0 / (level() + 9);
}

void Score::add_rows(int cleared) {
    static const int awards[] = {0, 100, 300, 500, 800};
    if (cleared < 1 || cleared > 4) return;

    // Price the clear at the old level. Stay within the file's signed 32-bit range.
    const long long total = points_ + static_cast<long long>(awards[cleared]) * level();
    points_ = total > INT32_MAX ? INT32_MAX : static_cast<int>(total);
    rows_ = rows_ > INT32_MAX - cleared ? INT32_MAX : rows_ + cleared;
}
