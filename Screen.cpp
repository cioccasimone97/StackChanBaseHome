#include "Screen.h"

void UpdateTime::record() {
  struct tm local;
  if (getLocalTime(&local, 0)) {
    strftime(value, sizeof(value), "%d/%m/%Y %H:%M:%S", &local);
  } else {
    value[0] = 0;
  }
}

String UpdateTime::text() const {
  return value[0] ? value : "--/--/---- --:--:--";
}
