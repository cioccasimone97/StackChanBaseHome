#include "Screen.h"
#include "Display.h"
#include "AppNetwork.h"
#include "config.h"
#include <ArduinoJson.h>

namespace {
UpdateTime updatedAt;
String localAddress, publicAddress;

void fetch() {
  if (WiFi.status() != WL_CONNECTED) {
    publicAddress = "WiFi disconnesso.";
    localAddress = "N/D";
    return;
  }
  localAddress = WiFi.localIP().toString();

  WiFiClient client;
  HTTPClient request;
  configureHttp(request, 5000);
  if (request.begin(client, "http://api.ipify.org/?format=json") && request.GET() == HTTP_CODE_OK) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, request.getStream());
    if (!error && doc["ip"].is<const char*>()) {
      publicAddress = doc["ip"].as<String>();
      updatedAt.record();
    } else {
      publicAddress = "Errore parsing JSON";
    }
  } else {
    publicAddress = "Errore connessione 80";
  }
  request.end();
}

void draw() {
  auto& display = M5StackChan.Display();

  if (!localAddress.length()) localAddress = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("N/D");
  drawPanel("IP");

  display.setTextSize(2);
  display.setTextDatum(textdatum_t::top_center);  // Centrato orizzontalmente in alto per ogni riga

  int startY = bodyCenterY - 50;  // Sposta in alto per fare spazio a 4-5 righe
  int stepY = 20;                 // Spaziatura tra una riga e la successiva

  // ---- RIGA 1: IP pubblico (Titolo) ----
  display.setTextColor(TFT_BLACK);  // Ombra
  display.drawString("IP pubblico:", centerX + 1, startY + 1);
  display.setTextColor(TFT_YELLOW);
  display.drawString("IP pubblico:", centerX, startY);

  // ---- RIGA 2: Valore IP pubblico ----
  display.setTextColor(TFT_BLACK);
  display.drawString(publicAddress, centerX + 1, startY + stepY + 1);
  display.setTextColor(TFT_WHITE);
  display.drawString(publicAddress, centerX, startY + stepY);

  // ---- RIGA 3: IP locale (Titolo) ----
  display.setTextColor(TFT_BLACK);
  display.drawString("IP locale:", centerX + 1, startY + (stepY * 2.5) + 1);
  display.setTextColor(TFT_YELLOW);
  display.drawString("IP locale:", centerX, startY + (stepY * 2.5));

  // ---- RIGA 4: Valore IP locale ----
  display.setTextColor(TFT_BLACK);
  display.drawString(localAddress, centerX + 1, startY + (stepY * 3.5) + 1);
  display.setTextColor(TFT_WHITE);
  display.drawString(localAddress, centerX, startY + (stepY * 3.5));

  drawFooterBar("Ultimo aggiornamento: " + updatedAt.text());
}
}  // namespace

Screen ipScreen = {fetch, draw, nullptr};
