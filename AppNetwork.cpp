#include "AppNetwork.h"
#include "Display.h"
#include "config.h"

void connectWifi() {
  showMessage("Connessione WiFi...");
  const char* ssid = SECRET_WIFI_SSID;
  const char* password = SECRET_WIFI_PASS;
  WiFi.begin(ssid, password);

  int dots = 0;
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < WIFI_TIMEOUT_MS) {
    delay(500);
    String connectingMsg = "Connessione WiFi";
    for (int i = 0; i <= (dots % 3); i++) {
      connectingMsg += ".";
    }
    showMessage(connectingMsg.c_str());
    dots++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    showMessage("WiFi Connesso!");
    delay(500);
  } else {
    // L'avvio prosegue anche senza rete: le funzioni di stato ritenteranno in seguito.
    showMessage("WiFi non connesso");
  }
}

void syncClock() {
  // Avvia SNTP anche offline: si sincronizzerà automaticamente a una successiva connessione WiFi.
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  setenv("TZ", "CET-1CEST,M3.5.0/2,M10.5.0/3", 1);
  tzset();
  if (WiFi.status() == WL_CONNECTED) {
    showMessage("Sincronizzazione ora...");
    struct tm timeinfo;
    getLocalTime(&timeinfo, 1500);  // SNTP prosegue in background.
  }
}

void logHeap(const char* context) {
  Serial.printf("Heap %s - libero: %u, minimo: %u, blocco max: %u\n", context, ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap());
}
