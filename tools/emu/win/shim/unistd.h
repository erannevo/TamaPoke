// Windows stand-in for the two POSIX calls main_sdl.cpp makes: read() on
// stdin (the serial console) and usleep(). See win_stdin.cpp.
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef intptr_t ssize_t;

ssize_t emu_win_read(int fd, void *buf, size_t n);
void emu_win_usleep(unsigned long usec);

inline ssize_t read(int fd, void *buf, size_t n) { return emu_win_read(fd, buf, n); }
inline int usleep(unsigned long usec) { emu_win_usleep(usec); return 0; }
