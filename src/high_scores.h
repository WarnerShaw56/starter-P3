#ifndef COURSE_HIGH_SCORES_H
#define COURSE_HIGH_SCORES_H

#include <string>

class HighScores {
public:
    HighScores();

    int count() const { return count_; }
    int at(int index) const; // Zero-based, or -1 for an unused rank.
    bool add(int score);     // True if the score took a place in the top five.

    // Create a missing file. Accept regular, non-link files up to 32 MiB.
    // Skip bad lines. A rejected file or I/O failure leaves the current table intact.
    bool load(const std::string &path);
    bool save(const std::string &path) const;

private:
    static constexpr int capacity_ = 5;
    int scores_[capacity_];
    int count_;
};

#endif // COURSE_HIGH_SCORES_H
