#include "Screen.h"
#include "Display.h"
#include "AppNetwork.h"
#include "config.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <WiFiClientSecure.h>

namespace {
UpdateTime updatedAt;
constexpr uint16_t FOOTBALL_COLOR = 0x03E0;
int matchCount = 0;
int totalFootballPages = 0;
int currentFootballPage = 0;

struct Match {
  String competition;
  String homeTeam;
  String awayTeam;
  int homeScore;
  int awayScore;
  String status;
  String matchTime;
  String fullUtcDate;
};
Match matches[MAX_MATCHES];
struct DisplayRow {
  bool isHeader;
  uint8_t matchIndex;  // Anche le intestazioni fanno riferimento alla partita.
};
struct Page {
  DisplayRow rows[MAX_ROWS_PER_PAGE];
  int rowCount = 0;
};
Page footballPages[MAX_PAGES];
String statusMessage = "Caricamento...";

void buildFootballPages() {
  totalFootballPages = 0;
  if (matchCount == 0) return;

  int pageIndex = 0;
  footballPages[pageIndex].rowCount = 0;

  for (int i = 0; i < matchCount; i++) {
    bool needsHeader = i == 0 || matches[i].competition != matches[i - 1].competition;
    int rowsNeeded = needsHeader ? 2 : 1;  // Serve 1 riga per header + 1 riga per partita, oppure solo 1 riga partita

    // Se non c'è spazio sufficiente in questa pagina, passa alla successiva
    if (footballPages[pageIndex].rowCount + rowsNeeded > MAX_ROWS_PER_PAGE) {
      if (pageIndex + 1 >= MAX_PAGES) break;
      pageIndex++;
      needsHeader = true;
      footballPages[pageIndex].rowCount = 0;
    }

    Page& page = footballPages[pageIndex];
    const auto index = static_cast<uint8_t>(i);
    if (needsHeader) page.rows[page.rowCount++] = {true, index};
    page.rows[page.rowCount++] = {false, index};
  }

  totalFootballPages = pageIndex + 1;
  currentFootballPage = 0;
}

void loadMatches(JsonArray matchesArray) {
  matchCount = 0;

  for (JsonObject match : matchesArray) {
    if (matchCount >= MAX_MATCHES) break;

    matches[matchCount].competition = match["competition"]["name"] | "Altre";

    String home = match["homeTeam"]["shortName"] | match["homeTeam"]["name"].as<const char*>();
    String away = match["awayTeam"]["shortName"] | match["awayTeam"]["name"].as<const char*>();

    if (home.length() > 11) home = home.substring(0, 10) + ".";
    if (away.length() > 11) away = away.substring(0, 10) + ".";

    matches[matchCount].homeTeam = home;
    matches[matchCount].awayTeam = away;

    matches[matchCount].homeScore = match["score"]["fullTime"]["home"].isNull() ? -1 : match["score"]["fullTime"]["home"].as<int>();
    matches[matchCount].awayScore = match["score"]["fullTime"]["away"].isNull() ? -1 : match["score"]["fullTime"]["away"].as<int>();

    matches[matchCount].status = match["status"] | "TIMED";

    // Data/ora ISO per ordinamento (es: "2026-09-21T20:45:00Z")
    String utcDate = match["utcDate"] | "";
    matches[matchCount].fullUtcDate = utcDate;

    if (utcDate.length() >= 16) {
      matches[matchCount].matchTime = utcDate.substring(11, 16);  // "HH:MM"
    } else {
      matches[matchCount].matchTime = "--:--";
    }

    matchCount++;
  }

  // Ordinamento DECRESCENTE per data/ora di inizio
  if (matchCount > 1) {
    std::sort(matches, matches + matchCount, [](const Match& a, const Match& b) {
      return a.fullUtcDate > b.fullUtcDate;
    });
  }

  // Costruisce le pagine bilanciando righe header e righe partite
  buildFootballPages();
}

void fetch() {
  if (WiFi.status() != WL_CONNECTED) {
    statusMessage = "WiFi disconnesso";
    return;
  }

  // Evita un reset per esaurimento heap se altri stati hanno già usato molta RAM.
  if (ESP.getFreeHeap() < MIN_FREE_HEAP_FOR_FOOTBALL) {
    statusMessage = "Memoria insufficiente";
    Serial.printf("Football skipped, heap libero: %u\n", ESP.getFreeHeap());
    return;
  }

  logHeap("calcio prima");

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;

  String requestUrl = "https://api.football-data.org/v4/matches";
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 0)) {
    statusMessage = "Ora non sincronizzata";
    return;
  }
  char dateBuffer[11];
  strftime(dateBuffer, sizeof(dateBuffer), "%Y-%m-%d", &timeinfo);
  // Senza intervallo data l'API può restituire molte competizioni e saturare l'heap.
  requestUrl += "?dateFrom=" + String(dateBuffer) + "&dateTo=" + String(dateBuffer);

  if (http.begin(client, requestUrl)) {
    configureHttp(http, 10000);
    http.addHeader("User-Agent", "ESP32-M5Stack/1.0");
    const char* apiKey = SECRET_FOOTBALL_API_KEY;
    http.addHeader("X-Auth-Token", apiKey);

    int responseCode = http.GET();

    if (responseCode == HTTP_CODE_OK) {
      // Il payload completo contiene molti campi inutilizzati e può esaurire l'heap.
      // Il filtro [0] si applica a tutti gli elementi dell'array matches.
      JsonDocument footballFilter;
      footballFilter["matches"][0]["competition"]["name"] = true;
      footballFilter["matches"][0]["homeTeam"]["shortName"] = true;
      footballFilter["matches"][0]["homeTeam"]["name"] = true;
      footballFilter["matches"][0]["awayTeam"]["shortName"] = true;
      footballFilter["matches"][0]["awayTeam"]["name"] = true;
      footballFilter["matches"][0]["score"]["fullTime"]["home"] = true;
      footballFilter["matches"][0]["score"]["fullTime"]["away"] = true;
      footballFilter["matches"][0]["status"] = true;
      footballFilter["matches"][0]["utcDate"] = true;

      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(footballFilter));

      if (!error) {
        loadMatches(doc["matches"].as<JsonArray>());
        statusMessage = "Partite aggiornate";

        updatedAt.record();
      } else {
        statusMessage = "Errore JSON";
        Serial.printf("Football JSON error: %s, heap libero: %u\n", error.c_str(), ESP.getFreeHeap());
      }

    } else {
      statusMessage = "Errore HTTP " + String(responseCode);
      Serial.printf("Football HTTP error: %d\n", responseCode);
    }
    http.end();
  } else {
    statusMessage = "Errore Connessione";
  }

  logHeap("calcio dopo");
}

void draw() {
  auto& display = M5StackChan.Display();
  display.fillScreen(TFT_BLACK);

  drawTitleBar(FOOTBALL_COLOR, "PARTITE DI OGGI");
  ledColor = FOOTBALL_COLOR;

  if (matchCount == 0 || totalFootballPages == 0) {
    display.setTextSize(2);
    display.setTextColor(TFT_YELLOW);
    display.setTextDatum(textdatum_t::middle_center);
    display.drawString(statusMessage, centerX, 120);
    drawFooterBar("Ultimo agg: " + updatedAt.text());
    return;
  }

  // Assicura che l'indice di pagina sia entro i limiti
  if (currentFootballPage >= totalFootballPages) {
    currentFootballPage = 0;
  }

  int startY = TITLE_HEIGHT;
  int rowHeight = 20;
  int currentY = startY;

  Page& activePage = footballPages[currentFootballPage];

  // Renderizza esattamente gli elementi pre-calcolati per la pagina attiva
  for (int r = 0; r < activePage.rowCount; r++) {
    DisplayRow& row = activePage.rows[r];

    if (row.isHeader) {
      // Intestazione Competizione
      display.fillRect(0, currentY, screenWidth, rowHeight, 0x39C4);  // Sfondo intestazione
      display.setTextSize(1);
      display.setTextColor(TFT_YELLOW);
      display.setTextDatum(textdatum_t::middle_center);
      display.drawString("-- " + matches[row.matchIndex].competition + " --", centerX, currentY + (rowHeight / 2));
    } else {
      // Riga Partita (sfondo alternato)
      if (r % 2 == 0) {
        display.fillRect(0, currentY, screenWidth, rowHeight, 0x1082);
      }

      display.setTextSize(1);

      // Casa
      display.setTextColor(TFT_WHITE);
      display.setTextDatum(textdatum_t::middle_left);
      const Match& match = matches[row.matchIndex];
      display.drawString(match.homeTeam, 10, currentY + (rowHeight / 2));

      // Risultato / Ora
      String scoreOrTime = "";
      uint16_t statusColor = TFT_LIGHTGREY;

      if (match.status == "IN_PLAY" || match.status == "PAUSED") {
        scoreOrTime = String(match.homeScore) + " - " + String(match.awayScore);
        statusColor = TFT_GREEN;
      } else if (match.status == "FINISHED") {
        scoreOrTime = String(match.homeScore) + " - " + String(match.awayScore);
        statusColor = TFT_WHITE;
      } else {
        scoreOrTime = match.matchTime;
        statusColor = TFT_CYAN;
      }

      display.setTextColor(statusColor);
      display.setTextDatum(textdatum_t::middle_center);
      display.drawString(scoreOrTime, centerX, currentY + (rowHeight / 2));

      // Ospite
      display.setTextColor(TFT_WHITE);
      display.setTextDatum(textdatum_t::middle_right);
      display.drawString(match.awayTeam, screenWidth - 10, currentY + (rowHeight / 2));
    }

    currentY += rowHeight;
  }

  drawFooterBar("Pag " + String(currentFootballPage + 1) + "/" + String(totalFootballPages) + " - " + updatedAt.text());
}

void navigate(bool forward) {
  if (totalFootballPages <= 1) return;
  currentFootballPage = nextIndex(currentFootballPage, totalFootballPages, forward);
  draw();
}
}  // namespace

Screen footballScreen = {fetch, draw, navigate};
