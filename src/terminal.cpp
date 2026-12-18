#include "terminal.hpp"
#include <cstdio>
#include <ncurses.h>

Terminal::Terminal()
{
    // ncurses owns terminal setup/teardown and (later) input.
    // Drawing bypasses it: frames are written with printf-style escape codes,
    // so stdscr must never be modified or refreshed after this point.
    initscr();
    noecho();
    cbreak();
    curs_set(0);
    refresh(); // flush ncurses' setup (alternate screen, cleared) once
}

Terminal::~Terminal()
{
    fputs("\x1b[0m", stdout);
    fflush(stdout);
    endwin(); // restores cursor, screen and tty modes
}

void Terminal::Present(const std::string& frameText)
{
    fwrite(frameText.data(), 1, frameText.size(), stdout);
    fflush(stdout);
}
