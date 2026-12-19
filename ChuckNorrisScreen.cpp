#include "Screen.h"
#include "Display.h"
#include "AppNetwork.h"
#include "MyMemory.h"
#include "config.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>

namespace {
UpdateTime updatedAt;
String message = "Caricamento...";
int page = 0, pageCount = 1;
constexpr int LINES_PER_PAGE = 8;

String fetchJoke() {
  WiFiClientSecure client;
  client.setInsecure();
  client.setHandshakeTimeout(5);
  HTTPClient request;
  configureHttp(request, 3000);
  String joke;
  if (request.begin(client, "https://api.chucknorris.io/jokes/random") &&
      request.GET() == HTTP_CODE_OK) {
    static char body[1536];
    int size = request.getSize();
    size_t limit = size < 0 ? sizeof(body) : min(sizeof(body), size_t(size));
    size_t received = request.getStream().readBytes(body, limit);
    JsonDocument filter;
    filter["value"] = true;
    JsonDocument doc;
    if (received < sizeof(body) && (size < 0 || received == limit) &&
        !deserializeJson(doc, body, received, DeserializationOption::Filter(filter))) {
      joke = doc["value"] | "";
      joke.trim();
    }
  }
  request.end();
  return joke;
}

void fetch() {
  page = 0;
  drawFooterBar("Caricamento...");
  if (WiFi.status() != WL_CONNECTED) {
    message = "WiFi disconnesso.";
    return;
  }
  String joke = fetchJoke();
  if (!joke.length()) {
    message = "Battuta non disponibile.";
    return;
  }
  if (joke.length() > MYMEMORY_MAX_BYTES) {
    message = "Battuta troppo lunga per la traduzione.";
    return;
  }
  String translation = translateText(joke, "en", "it");
  if (!translation.length() || translation.length() > 2 * MYMEMORY_MAX_BYTES) {
    message = "Traduzione non disponibile.";
    return;
  }
  translation.replace('\n', ' ');
  translation.replace('\r', ' ');
  message = translation;
  updatedAt.record();
}

void draw() {
  auto& display = M5StackChan.Display();
  drawPanel("Chuck Norris");
  display.setTextColor(TFT_BLACK);
  String lines[LINES_PER_PAGE];
  int count = 0;
  size_t start = 0;
  while (start < message.length()) {
    size_t end = start, space = start;
    while (end < message.length()) {
      if (message[end] == ' ') space = end;
      // Non dividere i caratteri UTF-8 tra due righe.
      size_t next = end + 1;
      while (next < message.length() && (message[next] & 0xC0) == 0x80) ++next;
      if (display.textWidth(message.substring(start, next)) > screenWidth - 20) {
        if (space > start) end = space;
        if (end == start) end = next;
        break;
      }
      end = next;
    }
    if (count / LINES_PER_PAGE == page) {
      lines[count % LINES_PER_PAGE] = message.substring(start, end);
    }
    ++count;
    start = end;
    while (start < message.length() && message[start] == ' ') ++start;
  }
  pageCount = (count + LINES_PER_PAGE - 1) / LINES_PER_PAGE;
  int visible = min(LINES_PER_PAGE, count - page * LINES_PER_PAGE);
  int y = bodyCenterY - (visible - 1) * 11;
  for (int i = 0; i < visible; ++i) {
    display.drawString(lines[i], centerX, y + i * 22);
  }
  String footer = "Tocca per una nuova battuta  " + updatedAt.text();
  if (pageCount > 1) {
    footer = String(page + 1) + "/" + pageCount + "  Tocco: nuova | Tieni premuto: sfoglia";
  }
  drawFooterBar(footer);
}

void navigate(bool forward) {
  if (pageCount <= 1) return;
  page = nextIndex(page, pageCount, forward);
  draw();
}

bool tick(bool tapped) {
  unsigned long last = chuckNorrisScreen.lastAttemptMs;
  return tapped || !last || millis() - last > REFRESH_INTERVAL_MS;
}
}  // namespace

Screen chuckNorrisScreen = {fetch, draw, navigate, tick};
