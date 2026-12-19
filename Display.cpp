#include "Display.h"
#include "config.h"

int screenWidth, screenHeight, centerX, centerY, bodyCenterY;
uint16_t ledColor = TFT_BLACK;

namespace {
constexpr int BATTERY_WIDTH = 38;
constexpr int BATTERY_HEIGHT = 16;
unsigned long lastBatteryCheck = 0;
bool ledsEnabled = true;
}

void initDisplay() {
  auto& display = M5StackChan.Display();
  centerX = display.width() / 2;
  centerY = display.height() / 2;
  bodyCenterY = centerY + 10;
  screenWidth = display.width();
  screenHeight = display.height();

  display.setTextDatum(textdatum_t::middle_center);
  display.setTextSize(2);
}

void showMessage(const char* text) {
  auto& display = M5StackChan.Display();

  display.fillScreen(TFT_BLACK);

  // Imposta parametri grafici
  display.setTextSize(2);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.setTextDatum(textdatum_t::middle_center);

  // Gestione delle righe multiple se il testo contiene '\n'
  String str(text);
  int firstNewLine = str.indexOf('\n');

  if (firstNewLine == -1) {
    display.drawString(str, centerX, centerY);
  } else {
    int yOffset = -15;  // Spaziatura iniziale per centrare il blocco
    int startIdx = 0;

    while (true) {
      int nextNewLine = str.indexOf('\n', startIdx);
      String line = "";

      if (nextNewLine == -1) {
        line = str.substring(startIdx);
      } else {
        line = str.substring(startIdx, nextNewLine);
      }

      display.drawString(line, centerX, centerY + yOffset);
      yOffset += 25;  // Distanza verticale tra una riga e la successiva

      if (nextNewLine == -1) break;
      startIdx = nextNewLine + 1;
    }
  }
}

void drawTitleBar(uint16_t color, const String& text) {
  lastBatteryCheck = 0;  // La barra copre anche la batteria.
  auto& display = M5StackChan.Display();
  display.fillRect(0, 0, screenWidth, TITLE_HEIGHT, color);
  display.drawFastHLine(0, TITLE_HEIGHT, screenWidth, TFT_BLACK);  // Bordo inferiore della barra
  display.setTextColor(TFT_WHITE, color);
  display.setTextSize(2);
  display.setTextDatum(textdatum_t::middle_center);
  display.drawString(text, screenWidth / 2, 17);
}

void drawPanel(const String& title) {
  auto& display = M5StackChan.Display();
  display.fillScreen(TFT_BLACK);

  drawTitleBar(TFT_BLACK, title);

  const uint16_t panelColor = display.color565(140, 140, 140);
  const uint16_t borderColor = display.color565(180, 180, 180);

  display.fillRoundRect(0, TITLE_HEIGHT, screenWidth, screenHeight - TITLE_HEIGHT, 8, panelColor);
  display.drawRoundRect(0, TITLE_HEIGHT, screenWidth, screenHeight - TITLE_HEIGHT, 8, borderColor);

  ledColor = panelColor;
}

void drawFooterBar(const String& text) {
  auto& display = M5StackChan.Display();
  display.fillRect(0, screenHeight - 15, screenWidth, 15, TFT_BLACK);
  display.setTextSize(1);
  display.setTextDatum(textdatum_t::middle_center);
  display.setTextColor(TFT_BLACK);
  display.drawString(text, centerX + 2, (screenHeight - 10) + 2);
  display.setTextSize(1);
  display.setTextDatum(textdatum_t::middle_center);
  display.setTextColor(TFT_WHITE);
  display.drawString(text, centerX, screenHeight - 10);
}

void updateLeds(uint8_t brightness) {
  static int32_t previousColor = -1;
  static uint8_t previousBrightness = 0;
  const uint16_t color = ledsEnabled ? ledColor : TFT_BLACK;
  if (color == previousColor && brightness == previousBrightness) return;

  const uint8_t r = (((color & 0xF800) >> 8) * brightness) / 255;
  const uint8_t g = (((color & 0x07E0) >> 3) * brightness) / 255;
  const uint8_t b = (((color & 0x001F) << 3) * brightness) / 255;
  for (int led = 0; led < LED_COUNT; led++) {
    M5StackChan.setRgbColor(led, r, g, b);
  }
  M5StackChan.refreshRgb();
  previousColor = color;
  previousBrightness = brightness;
}

uint8_t batteryVoltageToPercent(float voltage) {
  // Curva approssimata LiPo 1S: protegge anche da valori INA226 non validi.
  if (voltage <= 3.20f) return 0;
  if (voltage >= 4.20f) return 100;
  return static_cast<uint8_t>((voltage - 3.20f) * 100.0f);
}

void drawBattery(int xBattery, int yBattery, uint8_t percentage, bool isCharging) {
  auto& display = M5StackChan.Display();

  // Limita la percentuale tra 0 e 100 per sicurezza
  if (percentage > 100) percentage = 100;

  // 1. Disegna il bordo esterno del corpo (bianco)
  display.drawRect(xBattery, yBattery, BATTERY_WIDTH, BATTERY_HEIGHT, TFT_WHITE);

  // 2. Disegna il "piolo" positivo a destra (rettangolo pieno bianco)
  display.fillRect(xBattery + BATTERY_WIDTH, yBattery + 4, 3, BATTERY_HEIGHT - 8, TFT_WHITE);

  // 3. Calcola lo spazio interno e l'area di riempimento
  int innerMargin = 2;  // Margine tra bordo e riempimento
  int maxWidthFill = BATTERY_WIDTH - (innerMargin * 2);
  int currentFillWidth = (maxWidthFill * percentage) / 100;

  // Colora lo sfondo interno di nero (per azzerare la carica precedente)
  display.fillRect(xBattery + innerMargin, yBattery + innerMargin, maxWidthFill, BATTERY_HEIGHT - (innerMargin * 2), TFT_BLACK);

  // 4. Determina il colore in base allo stato di carica e alla percentuale
  uint16_t fillColor = TFT_GREEN;
  if (isCharging) {
    fillColor = 0x03E0;  // Verde più scuro (Dark Green in RGB565)
  } else if (percentage < 5) {
    fillColor = TFT_RED;
  } else if (percentage < 20) {
    fillColor = 0xFD20;  // Arancione (Orange in RGB565)
  } else if (percentage < 50) {
    fillColor = TFT_YELLOW;
  }

  // 5. Disegna la parte colorata in base alla percentuale
  if (currentFillWidth > 0) {
    display.fillRect(xBattery + innerMargin, yBattery + innerMargin, currentFillWidth, BATTERY_HEIGHT - (innerMargin * 2), fillColor);
  }

  // 6. Scrive la percentuale al centro della batteria
  display.setTextDatum(textdatum_t::middle_center);
  display.setTextSize(1);
  display.setTextColor(TFT_BLUE);

  String battText = String(percentage) + "%";
  display.drawString(battText, xBattery + (BATTERY_WIDTH / 2), yBattery + (BATTERY_HEIGHT / 2));

  lastBatteryCheck = millis();
}

void updateIndicators() {
  if (M5.BtnPWR.wasClicked()) {
    ledsEnabled = !ledsEnabled;
  }

  updateLeds(LED_BRIGHTNESS);

  if (millis() - lastBatteryCheck > BATTERY_INTERVAL_MS || lastBatteryCheck == 0) {
    // Stack-chan misura la batteria tramite il proprio INA226; M5.Power non è il driver corretto.
    float batteryVoltage = M5StackChan.getBatteryVoltage();
    if (batteryVoltage > 0.0f) {
      float batteryCurrent = M5StackChan.getBatteryCurrent();
      drawBattery(screenWidth - (BATTERY_WIDTH + 8), 8, batteryVoltageToPercent(batteryVoltage), batteryCurrent < -0.01f);
    } else {
      lastBatteryCheck = millis();
    }
  }
}
