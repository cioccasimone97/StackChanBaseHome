#include "MyMemory.h"
#include "MyMemoryCA.h"
#include "AppNetwork.h"
#include "config.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>

namespace {
bool asciiAlphanumeric(uint8_t c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

bool validLanguage(const String& code) {
  if (code.length() < 2 || code.length() > 35) return false;
  for (size_t i = 0; i < code.length(); ++i) {
    char c = code[i];
    if (!asciiAlphanumeric(c) && c != '-') return false;
  }
  return true;
}

String readTranslation(Stream& stream) {
  JsonDocument filter;
  filter["responseStatus"] = true;
  filter["quotaFinished"] = true;
  filter["responseData"]["translatedText"] = true;
  JsonDocument doc;
  if (deserializeJson(doc, stream, DeserializationOption::Filter(filter)) ||
      doc["responseStatus"].as<int>() != 200 || doc["quotaFinished"].as<bool>()) {
    return "";
  }
  const char* result = doc["responseData"]["translatedText"] | "";
  String translation(result);
  translation.trim();
  return translation;
}
}  // namespace

String translateText(const String& text, const String& source, const String& target) {
  if (!text.length() || text.length() > MYMEMORY_MAX_BYTES ||
      !validLanguage(source) || !validLanguage(target)) return "";
  if (source.equalsIgnoreCase(target)) return text;
  if (WiFi.status() != WL_CONNECTED) return "";

  String url = "https://api.mymemory.translated.net/get?q=";
  if (!url.reserve(url.length() + 3 * text.length() + 13 + source.length() + target.length())) return "";
  constexpr char hex[] = "0123456789ABCDEF";
  for (size_t i = 0; i < text.length(); ++i) {
    uint8_t c = text[i];
    if (asciiAlphanumeric(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      url += char(c);
    } else {
      url += '%';
      url += hex[c >> 4];
      url += hex[c & 15];
    }
  }
  url += "&langpair=";
  url += source;
  url += "%7C";
  url += target;

  WiFiClientSecure client;
  client.setCACert(MYMEMORY_CA);
  client.setHandshakeTimeout(5);
  HTTPClient request;
  configureHttp(request, 3000);
  String translation;
  if (request.begin(client, url) && request.GET() == HTTP_CODE_OK) {
    translation = readTranslation(request.getStream());
  }
  request.end();
  return translation;
}
