#include "Screen.h"
#include "Display.h"
#include "AppNetwork.h"
#include "config.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>

namespace {
UpdateTime updatedAt;
int currentId = 0;
String name;
const char* message = "Caricamento...";
uint8_t sprite[POKEMON_MAX_PNG_BYTES];
size_t spriteSize = 0;

bool startRequest(HTTPClient& request, WiFiClientSecure& client, const String& url) {
  client.setInsecure();
  client.setHandshakeTimeout(4);
  configureHttp(request, 3000);
  return request.begin(client, url) && request.GET() == HTTP_CODE_OK;
}

String fetchName(int id) {
  WiFiClientSecure client;
  HTTPClient request;
  if (!startRequest(request, client, "https://pokeapi.co/api/v2/pokemon-species/" + String(id) + "/")) {
    return "";
  }
  // Ignora descrizioni, generazioni e altri dati della specie.
  JsonDocument filter;
  filter["id"] = true;
  filter["names"][0]["language"]["name"] = true;
  filter["names"][0]["name"] = true;
  JsonDocument doc;
  if (deserializeJson(doc, request.getStream(), DeserializationOption::Filter(filter)) ||
      doc["id"] != id) return "";
  for (JsonObject item : doc["names"].as<JsonArray>()) {
    if (item["language"]["name"] == "it") return item["name"] | "";
  }
  return "";
}

size_t fetchSprite(int id) {
  WiFiClientSecure client;
  HTTPClient request;
  if (!startRequest(request, client,
      "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/" + String(id) + ".png")) {
    return 0;
  }
  int size = request.getSize();
  if (size == 0 || size > int(sizeof(sprite))) return 0;
  const size_t limit = size < 0 ? sizeof(sprite) : size_t(size);
  auto& stream = request.getStream();
  size_t received = 0;
  unsigned long start = millis();
  // Alcune risposte non indicano Content-Length. Verifica anche il blocco finale IEND.
  while (received < limit && millis() - start < 4000) {
    int available = stream.available();
    if (available <= 0) {
      if (!stream.connected()) break;
      delay(1);
      continue;
    }
    int count = stream.read(sprite + received, min(size_t(available), limit - received));
    if (count <= 0) return 0;
    received += count;
    if (received >= 45 && !memcmp(sprite + received - 8, "IEND\xae\x42\x60\x82", 8)) {
      if (size >= 0 && received != limit) return 0;
      if (memcmp(sprite, "\x89PNG\r\n\x1a\n", 8)) return 0;
      // Lo sprite frontale standard misura 96 x 96 pixel.
      if (memcmp(sprite + 16, "\0\0\0\x60\0\0\0\x60", 8)) return 0;
      return received;
    }
  }
  return 0;
}

void fetch() {
  spriteSize = 0;
  if (WiFi.status() != WL_CONNECTED) {
    message = "WiFi disconnesso.";
    return;
  }
  // Salta l'ultimo numero mostrato senza ripetere l'estrazione.
  int id = random(1, currentId ? POKEMON_MAX_ID : POKEMON_MAX_ID + 1);
  if (currentId && id >= currentId) ++id;
  name = fetchName(id);
  if (!name.length()) {
    message = "Nome non disponibile";
    return;
  }
  spriteSize = fetchSprite(id);
  if (!spriteSize) {
    message = "Immagine non disponibile";
    return;
  }
  currentId = id;
  updatedAt.record();
}

void draw() {
  auto& display = M5StackChan.Display();
  drawPanel("Pokedex");
  if (!pokemonScreen.lastAttemptMs) {
    drawFooterBar("Caricamento...");
    return;
  }
  display.setTextColor(TFT_BLACK);
  if (spriteSize && display.drawPng(sprite, spriteSize, centerX - 72, TITLE_HEIGHT + 2,
                                    144, 144, 0, 0, 1.5f, 1.5f)) {
    char number[8];
    snprintf(number, sizeof(number), "#%04d", currentId);
    String caption = String(number) + "  " + name;
    if (display.textWidth(caption) > screenWidth - 10) display.setTextSize(1);
    display.drawString(caption, centerX, screenHeight - 36);
    drawFooterBar("Tocca per un altro Pokemon  " + updatedAt.text());
  } else {
    display.drawString(spriteSize ? "Immagine non valida" : message, centerX, bodyCenterY);
    drawFooterBar("Tocca per riprovare");
  }
}

bool tick(bool tapped) {
  if (!tapped && pokemonScreen.lastAttemptMs) return false;
  drawFooterBar("Caricamento...");
  return true;
}
}  // namespace

Screen pokemonScreen = {fetch, draw, nullptr, tick};
