#include "Screen.h"
#include "Display.h"
#include "AppNetwork.h"
#include "config.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <strings.h>
#include <math.h>

namespace {
UpdateTime updatedAt;
enum class Phase { Ready, Shaking, Result };
Phase phase = Phase::Ready;
const char* message = nullptr;
unsigned long startedMs, lastFrameMs;
constexpr unsigned long FRAME_MS = 33;
int previousX, previousY;

struct Answer {
  const char* english;
  const char* italian;
};

constexpr Answer answers[] = {
  {"It is Certain.", "E' certo."},
  {"It is decidedly so.", "Decisamente si'."},
  {"Without a doubt.", "Senza dubbio."},
  {"Yes definitely.", "Si', sicuramente."},
  {"You may rely on it.", "Puoi contarci."},
  {"As I see it, yes.", "Secondo me, si'."},
  {"Most likely.", "Molto probabile."},
  {"Outlook good.", "Buone prospettive."},
  {"Yes.", "Si'."},
  {"Signs point to yes.", "Tutto indica di si'."},
  {"Reply hazy, try again.", "Non e' chiaro. Riprova."},
  {"Ask again later.", "Riprova piu' tardi."},
  {"Better not tell you now.", "Meglio tacere per ora."},
  {"Cannot predict now.", "Ora non posso dirlo."},
  {"Concentrate and ask again.", "Concentrati e riprova."},
  {"Don't count on it.", "Non contarci."},
  {"My reply is no.", "La mia risposta e' no."},
  {"My sources say no.", "Le mie fonti dicono no."},
  {"Outlook not so good.", "Prospettive sfavorevoli."},
  {"Very doubtful.", "Ne dubito molto."}
};

void drawBall(int x, int y, int offset) {
  auto& display = M5StackChan.Display();
  display.fillCircle(x, y, 35, TFT_BLACK);
  display.drawCircle(x, y, 35, TFT_WHITE);
  display.fillCircle(x - 18, y - 21, 4, TFT_WHITE);
  display.fillCircle(x + offset, y, 20, TFT_WHITE);
  display.setTextDatum(textdatum_t::middle_center);
  display.setTextColor(TFT_BLACK);
  display.setTextSize(3);
  display.drawString("8", x + offset, y);
  previousX = x;
  previousY = y;
}

void draw() {
  auto& display = M5StackChan.Display();
  drawPanel("Sfera magica");
  drawBall(centerX, bodyCenterY - 24, 0);
  display.setTextSize(2);
  display.setTextColor(TFT_YELLOW);
  const char* text = phase == Phase::Ready ? "Pensa a una domanda" :
                     phase == Phase::Shaking ? "La sfera si agita..." : message;
  display.drawString(text, centerX, bodyCenterY + 36);
  if (phase == Phase::Ready) drawFooterBar("Tocca per chiedere");
  else if (phase == Phase::Shaking) drawFooterBar("Attendi...");
  else drawFooterBar("Tocca per ricominciare  " + updatedAt.text());
}

bool tick(bool tapped) {
  unsigned long now = millis();
  if (phase != Phase::Shaking) {
    if (!tapped) return false;
    if (phase == Phase::Result) {
      phase = Phase::Ready;
    } else {
      phase = Phase::Shaking;
      startedMs = lastFrameMs = now;
    }
    draw();
    return false;
  }

  // Ogni richiesta, anche dopo un errore, segue un'intera animazione.
  unsigned long elapsed = now - startedMs;
  if (elapsed >= EIGHT_BALL_INTERVAL_MS) {
    M5StackChan.Display().fillCircle(previousX, previousY, 36, ledColor);
    drawBall(centerX, bodyCenterY - 24, 0);
    return true;
  }
  if (now - lastFrameMs >= FRAME_MS) {
    lastFrameMs = now;
    float t = float(elapsed) / EIGHT_BALL_INTERVAL_MS;
    float swing = sinf(3.141593f * t) * sinf(31.41593f * t);
    M5StackChan.Display().fillCircle(previousX, previousY, 36, ledColor);
    drawBall(centerX + roundf(40 * swing), bodyCenterY - 24 - roundf(12 * fabsf(swing)),
             roundf(9 * swing));
  }
  return false;
}

void fetch() {
  phase = Phase::Result;
  if (WiFi.status() != WL_CONNECTED) {
    message = "WiFi disconnesso.";
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient request;
  configureHttp(request, 3000);
  request.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  request.setRedirectLimit(2);
  message = "Servizio non disponibile";
  if (request.begin(client, "https://eightballapi.com/api") && request.GET() == HTTP_CODE_OK) {
    message = "Risposta non valida";
    // Limita anche le risposte prive di Content-Length.
    char body[512];
    int size = request.getSize();
    size_t length = size < 0 ? sizeof(body) : min(sizeof(body), size_t(size));
    size_t received = request.getStream().readBytes(body, length);
    JsonDocument doc;
    if (received < sizeof(body) && (size < 0 || received == length) &&
        !deserializeJson(doc, body, received)) {
      const char* reading = doc["reading"] | "";
      for (const auto& answer : answers) {
        if (strcasecmp(reading, answer.english) == 0) {
          message = answer.italian;
          updatedAt.record();
          break;
        }
      }
    }
  }
  request.end();
}
}  // namespace

Screen eightBallScreen = {fetch, draw, nullptr, tick};
