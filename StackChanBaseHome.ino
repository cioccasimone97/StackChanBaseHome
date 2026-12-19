#include "config.h"
#include "Display.h"
#include "AppNetwork.h"
#include "Screen.h"

Screen* const screens[] = {&weatherScreen, &newsScreen, &footballScreen, &ipScreen,
                           &eightBallScreen, &chuckNorrisScreen, &pokemonScreen,
                           &followMeScreen};
constexpr size_t SCREEN_COUNT = sizeof(screens) / sizeof(screens[0]);
size_t activeIndex = 0;

void setup() {
  M5StackChan.begin();
  Serial.printf("Reset reason: %d, heap libero: %u\n", esp_reset_reason(), ESP.getFreeHeap());
  initDisplay();
  connectWifi();
  syncClock();
  screens[activeIndex]->draw();
}

void loop() {
  M5StackChan.update();
  if (M5StackChan.TouchSensor.wasClicked()) {
    if (screens[activeIndex]->leave) screens[activeIndex]->leave();
    activeIndex = (activeIndex + 1) % SCREEN_COUNT;
    screens[activeIndex]->draw();
  }

  Screen& screen = *screens[activeIndex];
  bool tapped = false;
  if (screen.navigate || screen.tick) {
    auto touch = M5.Touch.getDetail();
    tapped = touch.wasClicked();
    bool navigate = &screen == &chuckNorrisScreen ? touch.wasHold() : tapped;
    if (navigate && screen.navigate) screen.navigate(touch.x >= centerX);
  }

  // Anche i tentativi falliti rispettano l'intervallo di aggiornamento.
  bool refresh = screen.tick ? screen.tick(tapped)
                             : (!screen.lastAttemptMs || millis() - screen.lastAttemptMs > REFRESH_INTERVAL_MS);
  if (refresh) {
    screen.fetch();
    screen.lastAttemptMs = millis();
    screen.draw();
  }
  updateIndicators();
  delay(5);
}
