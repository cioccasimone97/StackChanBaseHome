#include "Screen.h"
#include "Display.h"
#include "AppNetwork.h"
#include "config.h"

namespace {
String newsHeadlines[MAX_NEWS];
int newsCount = 0;
int currentNewsIndex = 0;

int readHeadlines(NetworkClient& stream) {
  int count = 0;
  bool inItem = false;
  bool inTag = false;
  bool collectingTitle = false;
  String tag;
  String title;
  tag.reserve(32);
  title.reserve(200);
  const unsigned long responseStart = millis();

  // Parser XML incrementale: non alloca l'intero RSS in una String temporanea.
  while ((stream.connected() || stream.available()) && millis() - responseStart < 10000 && count < MAX_NEWS) {
    if (!stream.available()) {
      delay(1);
      continue;
    }

    int value = stream.read();
    if (value < 0) continue;
    char character = static_cast<char>(value);

    if (character == '<') {
      inTag = true;
      tag = "";
    } else if (character == '>' && inTag) {
      inTag = false;
      tag.trim();
      if (tag == "item") {
        inItem = true;
      } else if (tag == "/item") {
        inItem = false;
        collectingTitle = false;
      } else if (inItem && tag == "title") {
        collectingTitle = true;
        title = "";
      } else if (inItem && tag == "/title" && collectingTitle) {
        collectingTitle = false;
        title.replace("&amp;", "&");
        title.replace("&quot;", "\"");
        title.replace("&#39;", "'");
        title.replace("&lt;", "<");
        title.replace("&gt;", ">");
        title.replace("]]>", "");
        title.trim();
        if (title.length() > 0) newsHeadlines[count++] = title;
      }
    } else if (inTag) {
      if (tag.length() < 31) tag += character;
      if (collectingTitle && tag == "![CDATA[") inTag = false;
    } else if (collectingTitle && title.length() < 200) {
      title += character;
    }
  }
  return count;
}

void fetch() {
  if (WiFi.status() != WL_CONNECTED) {
    newsHeadlines[0] = "WiFi disconnesso.";
    newsCount = 1;
    return;
  }

  logHeap("news prima");
  HTTPClient http;
  configureHttp(http, 8000);
  if (http.begin("https://www.ansa.it/sito/ansait_rss.xml") && http.GET() == HTTP_CODE_OK) {
    newsCount = readHeadlines(http.getStream());
    if (newsCount == 0) {
      newsHeadlines[0] = "Nessuna notizia disponibile.";
      newsCount = 1;
    }
  } else {
    newsHeadlines[0] = "Errore download notizie.";
    newsCount = 1;
  }

  http.end();
  logHeap("news dopo");
}

void draw() {
  auto& display = M5StackChan.Display();

  drawPanel("ANSA - ULTIME");

  // Parametri di rendering del testo all'interno del box
  display.setTextSize(2);
  display.setTextColor(TFT_BLACK);
  display.setTextDatum(textdatum_t::top_left);

  int textStartX = 10;
  int textStartY = TITLE_HEIGHT + 10;
  int maxWidth = screenWidth - (textStartX * 2);  // Larghezza massima disponibile in pixel
  int yOffset = 0;
  int lineHeight = 22;  // Spaziatura verticale tra una riga e l'altra

  if (newsCount <= 0) newsCount = 1;
  if (currentNewsIndex >= newsCount) currentNewsIndex = 0;

  const String& newsText = newsHeadlines[currentNewsIndex];
  String currentLine = "";

  // Analizziamo il testo parola per parola per fare il wrap corretto
  int startIdx = 0;
  while (startIdx < newsText.length()) {
    int spaceIdx = newsText.indexOf(' ', startIdx);
    String word = "";

    if (spaceIdx == -1) {
      word = newsText.substring(startIdx);
      startIdx = newsText.length();
    } else {
      word = newsText.substring(startIdx, spaceIdx + 1);  // mantiene lo spazio
      startIdx = spaceIdx + 1;
    }

    // Verifichiamo se aggiungendo questa parola superiamo la larghezza del box
    String testLine = currentLine + word;
    if (display.textWidth(testLine) > maxWidth && currentLine.length() > 0) {
      // Stampiamo la riga corrente
      if (textStartY + yOffset >= screenHeight - 15) break;
      display.setCursor(textStartX, textStartY + yOffset);
      display.print(currentLine);

      yOffset += lineHeight;
      currentLine = word;  // Inizia la nuova riga con la parola corrente
    } else {
      currentLine = testLine;
    }
  }

  // L'ultima riga non incontra un wrap e va quindi stampata fuori dal ciclo.
  if (currentLine.length() > 0 && textStartY + yOffset < screenHeight - 15) {
    display.setCursor(textStartX, textStartY + yOffset);
    display.print(currentLine);
  }

  drawFooterBar("Tocca display: notizia " + String(currentNewsIndex + 1) + "/" + String(newsCount));
}

void navigate(bool forward) {
  if (newsCount <= 1) return;
  currentNewsIndex = nextIndex(currentNewsIndex, newsCount, forward);
  draw();
}
}  // namespace

Screen newsScreen = {fetch, draw, navigate};
