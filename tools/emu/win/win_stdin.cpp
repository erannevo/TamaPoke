// Serial console on Windows: a thread blocks on stdin and queues the bytes,
// so the emulator's non-blocking select()/read() poll keeps working.
#include <stdio.h>
#include <string.h>
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <thread>
#include "shim/unistd.h"

namespace {
std::mutex gLock;
std::string gPending;
std::atomic<bool> gStarted{false};

void readerLoop() {
  char line[512];
  while (fgets(line, sizeof line, stdin)) {
    std::lock_guard<std::mutex> hold(gLock);
    gPending += line;
  }
}

void startReader() {
  bool expected = false;
  if (gStarted.compare_exchange_strong(expected, true)) std::thread(readerLoop).detach();
}
}  // namespace

int emu_win_stdin_ready() {
  startReader();
  std::lock_guard<std::mutex> hold(gLock);
  return gPending.empty() ? 0 : 1;
}

ssize_t emu_win_read(int fd, void *buf, size_t n) {
  if (fd != 0 || n == 0) return -1;
  startReader();
  std::lock_guard<std::mutex> hold(gLock);
  size_t take = gPending.size() < n ? gPending.size() : n;
  memcpy(buf, gPending.data(), take);
  gPending.erase(0, take);
  return (ssize_t)take;
}

void emu_win_usleep(unsigned long usec) {
  std::this_thread::sleep_for(std::chrono::microseconds(usec));
}
