// ============================================================================
//  platform.h  -  minimal console helpers, supplied by the course.
//
//  Real-time console games need two things the C++ standard library does not
//  provide: reading a key WITHOUT waiting for Enter, and clearing the screen.
//  Both are operating-system specific, so we hide them behind this header.
//
//  YOU DO NOT NEED TO UNDERSTAND platform.cpp TO USE THIS FILE.
//  Just call the functions below.
//
//  Typical use:
//
//      platform::RawMode raw;                 // turn on raw keyboard input
//      while (running) {
//          platform::clear_screen();
//          draw_everything();
//          if (platform::key_pressed()) {
//              int k = platform::read_key();
//              handle(k);
//          }
//          platform::sleep_ms(50);
//      }                                      // raw mode restored automatically
// ============================================================================
#ifndef COURSE_PLATFORM_H
#define COURSE_PLATFORM_H

namespace platform {

// Key codes returned by read_key() for keys that are not plain characters.
// Plain characters come back as their ASCII value ('a', ' ', '\n', ...).
enum Key {
    KEY_NONE  = 0,
    KEY_UP    = 1000,
    KEY_DOWN  = 1001,
    KEY_LEFT  = 1002,
    KEY_RIGHT = 1003,
    KEY_ESC   = 1004,
    KEY_END   = 1005   // Input stream closed.
};

// True if a key is waiting to be read. Never blocks.
bool key_pressed();

// Reads one key. Blocks until a key arrives. Returns an ASCII code or a Key.
int read_key();

// Clears the terminal and moves the cursor to the top-left corner.
void clear_screen();

// Moves the cursor to the top-left WITHOUT clearing. Redrawing over the old
// frame this way flickers much less than clear_screen() every frame.
void cursor_home();

// Shows or hides the blinking text cursor. Hide it during a game.
void show_cursor(bool visible);

// Pauses the program for the given number of milliseconds.
void sleep_ms(int milliseconds);

// ---------------------------------------------------------------------------
// RawMode - an RAII guard.
//
// Creating one switches the terminal into "give me keys immediately" mode.
// Destroying one puts the terminal back. Because the destructor runs even if
// your function returns early or throws, the terminal is never left broken.
//
// This is your first example of the pattern that C++ uses for ALL resource
// management: acquire in the constructor, release in the destructor.
// ---------------------------------------------------------------------------
class RawMode {
public:
    RawMode();
    ~RawMode();

private:
    // Copying a terminal-state guard makes no sense, so we forbid it.
    // Declaring these private and never defining them turns a misuse into a
    // link error: the caller compiles, then fails when the linker looks for
    // a body that was never written.
    RawMode(const RawMode&);
    RawMode &operator=(const RawMode&);

    bool active_;
};

} // namespace platform

#endif // COURSE_PLATFORM_H
