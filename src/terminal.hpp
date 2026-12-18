#ifndef TERMINALDEF
#define TERMINALDEF

#include <string>

// Owns the terminal session (ncurses setup/teardown and, later, input).
// Drawing bypasses ncurses: frames are written with printf-style escape codes,
// so stdscr must never be modified or refreshed while a Terminal exists.
class Terminal
{
    public:
    Terminal();
    ~Terminal();

    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    // Writes a frame built by BuildFrameText() with a single fwrite.
    void Present(const std::string& frameText);
};

#endif
