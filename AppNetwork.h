#pragma once

#include <WiFi.h>
#include <HTTPClient.h>

void connectWifi();
void syncClock();
void logHeap(const char* context);

inline void configureHttp(HTTPClient& http, uint16_t timeoutMs) {
  http.setConnectTimeout(5000);
  http.setTimeout(timeoutMs);
  // Lo stream deve essere leggibile senza decodificare i chunk HTTP.
  http.useHTTP10(true);
}
