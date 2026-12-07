// Windows stand-in for select() on stdin only, which is all main_sdl.cpp asks:
// "is a serial line waiting?". Winsock's select() works on sockets, not on the
// console, so stdin is read by a thread instead (win_stdin.cpp).
#pragma once

struct timeval { long tv_sec; long tv_usec; };
typedef struct { unsigned bits; } fd_set;
#define FD_ZERO(s) ((s)->bits = 0u)
#define FD_SET(fd, s) ((s)->bits |= 1u << (fd))
#define FD_ISSET(fd, s) (((s)->bits >> (fd)) & 1u)

int emu_win_stdin_ready();

inline int select(int, fd_set *readfds, fd_set *, fd_set *, struct timeval *) {
  return (readfds && FD_ISSET(0, readfds) && emu_win_stdin_ready()) ? 1 : 0;
}
