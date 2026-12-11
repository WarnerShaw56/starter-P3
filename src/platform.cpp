// ============================================================================
//  platform.cpp  -  operating-system specific implementation of platform.h
//
//  Students are welcome to read this, but it is NOT exam material. It exists
//  so that nobody loses a lab session to termios or the Windows console API.
// ============================================================================
#include "platform.h"

#include <cstdio>

#if defined(_WIN32)
// ---------------------------------------------------------------- Windows ---
#include <conio.h>
#include <windows.h>

namespace platform {

bool key_pressed() { return _kbhit() != 0; }

int read_key() {
    int c = _getch();
    if (c == 0 || c == 224) {          // an arrow key arrives as two bytes
        int c2 = _getch();
        switch (c2) {
            case 72: return KEY_UP;
            case 80: return KEY_DOWN;
            case 75: return KEY_LEFT;
            case 77: return KEY_RIGHT;
            default: return KEY_NONE;
        }
    }
    if (c == 27) return KEY_ESC;
    return c;
}

static void enable_vt() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode)) {
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}

void sleep_ms(int milliseconds) { Sleep(static_cast<DWORD>(milliseconds)); }

RawMode::RawMode() : active_(true) { enable_vt(); }
RawMode::~RawMode() { active_ = false; }

} // namespace platform

#else
// ------------------------------------------------------- Linux / WSL2 / macOS
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

namespace platform {
namespace {
termios g_saved_termios;
bool    g_have_saved = false;
} // namespace

static bool input_ready(int wait_ms) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    timeval timeout;
    timeout.tv_sec  = 0;
    timeout.tv_usec = wait_ms * 1000;
    return select(STDIN_FILENO + 1, &set, 0, 0, &timeout) > 0;
}

bool key_pressed() {
    return input_ready(0);
}

int read_key() {
    unsigned char c = 0;
    if (read(STDIN_FILENO, &c, 1) != 1) return KEY_END;

    if (c != 27) return static_cast<int>(c);

    // An escape byte: either a bare ESC key or the start of an arrow sequence
    // such as ESC '[' 'A'. If nothing follows quickly, it was a bare ESC.
    if (!input_ready(25)) return KEY_ESC;

    unsigned char b1 = 0;
    if (read(STDIN_FILENO, &b1, 1) != 1) return KEY_ESC;
    if (b1 != '[' && b1 != 'O') return KEY_NONE;

    // An incomplete arrow sequence must not stop the real-time loop.
    unsigned char b2 = 0;
    if (!input_ready(25) || read(STDIN_FILENO, &b2, 1) != 1) return KEY_NONE;

    switch (b2) {
        case 'A': return KEY_UP;
        case 'B': return KEY_DOWN;
        case 'C': return KEY_RIGHT;
        case 'D': return KEY_LEFT;
        default:  return KEY_NONE;
    }
}

void sleep_ms(int milliseconds) {
    if (milliseconds > 0) usleep(static_cast<useconds_t>(milliseconds) * 1000);
}

RawMode::RawMode() : active_(false) {
    if (!isatty(STDIN_FILENO)) return;     // running under CI or a pipe
    if (tcgetattr(STDIN_FILENO, &g_saved_termios) != 0) return;
    g_have_saved = true;

    termios raw = g_saved_termios;
    raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    raw.c_cc[VMIN]  = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == 0) active_ = true;
}

RawMode::~RawMode() {
    if (active_ && g_have_saved) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_saved_termios);
    }
    show_cursor(true);
    active_ = false;
}

} // namespace platform
#endif

// ----------------------------------------------------- shared by both sides --
namespace platform {

void clear_screen() {
    std::fputs("\033[2J\033[H", stdout);
    std::fflush(stdout);
}

void cursor_home() {
    std::fputs("\033[H", stdout);
    std::fflush(stdout);
}

void show_cursor(bool visible) {
    std::fputs(visible ? "\033[?25h" : "\033[?25l", stdout);
    std::fflush(stdout);
}

} // namespace platform
