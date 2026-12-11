#include "high_scores.h"

#include <cstdint>
#include <cstdio>

#if defined(_WIN32)
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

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

namespace {
constexpr int max_score_bytes = 32 * 1024 * 1024;

#if defined(_WIN32)
typedef HANDLE ScoreInput;

bool open_score_input(const char *path, ScoreInput &file) {
    file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
                       FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    BY_HANDLE_FILE_INFORMATION info;
    if (GetFileType(file) != FILE_TYPE_DISK || !GetFileInformationByHandle(file, &info) ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) != 0 ||
        info.nFileSizeHigh != 0 || info.nFileSizeLow > max_score_bytes) {
        CloseHandle(file);
        return false;
    }
    return true;
}

int read_score_bytes(ScoreInput file, char *buffer, int length) {
    DWORD used = 0;
    return ReadFile(file, buffer, static_cast<DWORD>(length), &used, nullptr)
               ? static_cast<int>(used) : -1;
}

bool close_score_input(ScoreInput file) { return CloseHandle(file) != 0; }

#else
typedef int ScoreInput;

bool open_score_input(const char *path, ScoreInput &file) {
    // Check the opened file itself. A FIFO must not wait for another process at open().
    file = open(path, O_RDONLY | O_CREAT | O_NONBLOCK | O_NOFOLLOW | O_NOCTTY, 0666);
    if (file < 0) return false;
    struct stat info;
    if (fstat(file, &info) == 0 && S_ISREG(info.st_mode) &&
        info.st_size >= 0 && info.st_size <= max_score_bytes) return true;
    close(file);
    return false;
}

int read_score_bytes(ScoreInput file, char *buffer, int length) {
    return static_cast<int>(read(file, buffer, static_cast<unsigned>(length)));
}

bool close_score_input(ScoreInput file) { return close(file) == 0; }
#endif
} // namespace

bool HighScores::load(const std::string &path) {
    ScoreInput file;
    if (!open_score_input(path.c_str(), file)) return false;

    HighScores loaded;
    char buffer[8192];
    // Mark an overlong line with length 12 and discard its tail until the newline.
    char line[12];
    int length = 0;
    int remaining = max_score_bytes;
    bool complete = false;
    while (true) {
        // The file can grow after the size check. One extra byte detects overflow.
        const int block_size = static_cast<int>(sizeof(buffer));
        const int wanted = remaining < block_size ? remaining + 1 : block_size;
        const int bytes = read_score_bytes(file, buffer, wanted);
        if (bytes < 0 || bytes > remaining) break;
        if (bytes == 0) {
            loaded.add(parse_score(line, length));
            complete = true;
            break;
        }
        remaining -= bytes;
        for (int i = 0; i < bytes; ++i) {
            if (buffer[i] == '\n') {
                loaded.add(parse_score(line, length));
                length = 0;
            } else if (length < static_cast<int>(sizeof(line))) {
                line[length++] = buffer[i];
            }
        }
    }
    if (!close_score_input(file) || !complete) return false;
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
