#pragma once

#include <Arduino.h>

struct Screen {
  void (*fetch)();
  void (*draw)();
  void (*navigate)(bool forward);
  unsigned long lastAttemptMs = 0;
};

extern Screen weatherScreen;
extern Screen newsScreen;
extern Screen footballScreen;
extern Screen ipScreen;

struct UpdateTime {
  char value[20] = {};
  void record();
  String text() const;
};

inline int nextIndex(int index, int count, bool forward) {
  return (index + (forward ? 1 : count - 1)) % count;
}
