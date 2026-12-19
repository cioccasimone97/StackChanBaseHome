#pragma once

#include <Arduino.h>

struct Screen {
  void (*fetch)();
  void (*draw)();
  void (*navigate)(bool forward);
  bool (*tick)(bool tapped) = nullptr;  // Se presente, decide quando richiedere i dati.
  unsigned long lastAttemptMs = 0;
  void (*leave)() = nullptr;
};

extern Screen weatherScreen;
extern Screen newsScreen;
extern Screen footballScreen;
extern Screen ipScreen;
extern Screen eightBallScreen;
extern Screen chuckNorrisScreen;
extern Screen pokemonScreen;
extern Screen followMeScreen;

struct UpdateTime {
  char value[20] = {};
  void record();
  String text() const;
};

inline int nextIndex(int index, int count, bool forward) {
  return (index + (forward ? 1 : count - 1)) % count;
}
