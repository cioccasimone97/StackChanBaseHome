void fetchPublicIP() {
  if (WiFi.status() != WL_CONNECTED) {
    currentPublicIP = "WiFi disconnesso.";
    currentLocalIP = "N/D";
    lastIPCheck = millis();
    return;
  }
  currentLocalIP = WiFi.localIP().toString();

  WiFiClient client;
  HTTPClient request;
  request.setConnectTimeout(5000);
  request.setTimeout(5000);
  request.useHTTP10(true);
  if (request.begin(client, "http://api.ipify.org/?format=json") && request.GET() == HTTP_CODE_OK) {
    DeserializationError error = deserializeJson(doc, request.getStream());
    if (!error && doc["ip"].is<const char*>()) {
      currentPublicIP = doc["ip"].as<String>();
      recordUpdate(STATE_IP);
    } else {
      currentPublicIP = "Errore parsing JSON";
    }
    doc.clear();
  } else {
    currentPublicIP = "Errore connessione 80";
  }
  request.end();
  lastIPCheck = millis();
}

void updateDisplayIP() {
  auto& display = M5StackChan.Display();

  display.fillScreen(TFT_BLACK);

  // BARRA DEL TITOLO IN ALTO
  drawTitleBar(TFT_BLACK, "IP");

  uint16_t COLOR_BOX = display.color565(140, 140, 140);
  uint16_t COLOR_BORDER = display.color565(180, 180, 180);

  display.fillRoundRect(0, hTitleBar, w, h - hTitleBar, 8, COLOR_BOX);
  display.drawRoundRect(0, hTitleBar, w, h - hTitleBar, 8, COLOR_BORDER);

  ledColor = COLOR_BOX;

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
  display.drawString(currentPublicIP, centerX + 1, startY + stepY + 1);
  display.setTextColor(TFT_WHITE);
  display.drawString(currentPublicIP, centerX, startY + stepY);

  // ---- RIGA 3: IP locale (Titolo) ----
  display.setTextColor(TFT_BLACK);
  display.drawString("IP locale:", centerX + 1, startY + (stepY * 2.5) + 1);
  display.setTextColor(TFT_YELLOW);
  display.drawString("IP locale:", centerX, startY + (stepY * 2.5));

  // ---- RIGA 4: Valore IP locale ----
  display.setTextColor(TFT_BLACK);
  display.drawString(currentLocalIP, centerX + 1, startY + (stepY * 3.5) + 1);
  display.setTextColor(TFT_WHITE);
  display.drawString(currentLocalIP, centerX, startY + (stepY * 3.5));

  drawFooterBar("Ultimo aggiornamento: " + lastUpdate(STATE_IP));
}
