#include "high_scores.h"

#include <cstdint>
#include <cstdio>

HighScores::HighScores() : scores_{}, count_(0) {}

int HighScores::at(int index) const {
    return index >= 0 && index < count_ ? scores_[index] : -1;
}

bool HighScores::add(int score) {
    if (score < 0) {
        return false;
    }
    int pos = 0;
    while (pos < count_ && scores_[pos] >= score) {
        ++pos;
    }
    if (pos == capacity_) {
        return false;
    }
    if (count_ < capacity_) {
        ++count_;
    }
    for (int i = count_ - 1; i > pos; --i) {
        scores_[i] = scores_[i - 1];
    }
    scores_[pos] = score;
    return true;
}

// A score is at most ten decimal digits. A wider accumulator fits all ten.
static int parse_score(const char *line, int length) {
    if (length > 0 && line[length - 1] == '\r') {
        --length;
    }
    if (length < 1 || length > 10) {
        return -1;
    }
    long long value = 0;
    for (int i = 0; i < length; ++i) {
        if (line[i] < '0' || line[i] > '9') {
            return -1;
        }
        value = value * 10 + (line[i] - '0');
    }
    return value <= INT32_MAX ? static_cast<int>(value) : -1;
}

bool HighScores::load(const std::string &path) {
    std::FILE *file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) {
        // On first launch, create an empty table. Never truncate an unreadable file.
        file = std::fopen(path.c_str(), "wbx");
        if (file == nullptr || std::fclose(file) != 0) return false;
        count_ = 0;
        return true;
    }
    HighScores loaded;
    // Ten digits, optional CR and one extra byte to mark an overlong line.
    // Discard its tail up to the newline so it cannot become a second score.
    char line[12];
    int length = 0;
    while (true) {
        const int ch = std::fgetc(file);
        if (ch == '\n' || ch == EOF) {
            loaded.add(parse_score(line, length));
            length = 0;
            if (ch == EOF) {
                break;
            }
        } else if (length < 12) {
            line[length++] = static_cast<char>(ch);
        }
    }
    const bool read_ok = std::ferror(file) == 0;
    if (std::fclose(file) != 0 || !read_ok) {
        return false;
    }
    *this = loaded;
    return true;
}

bool HighScores::save(const std::string &path) const {
    // Exclusive creation avoids overwriting another writer's temporary file.
    const std::string temp = path + ".tmp";
    std::FILE *file = std::fopen(temp.c_str(), "wbx");
    if (file == nullptr) {
        return false;
    }
    bool ok = true;
    for (int i = 0; i < count_; ++i) {
        if (std::fprintf(file, "%d\n", scores_[i]) < 0) {
            ok = false;
            break;
        }
    }
    // A buffered write may fail only on close. Keep the old file in that case.
    if (std::fclose(file) != 0) {
        ok = false;
    }
    const bool saved = ok && std::rename(temp.c_str(), path.c_str()) == 0;
    if (!saved && std::remove(temp.c_str()) != 0) {
        return false;
    }
    return saved;
}
