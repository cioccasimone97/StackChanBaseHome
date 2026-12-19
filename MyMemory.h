#pragma once

#include <Arduino.h>

// Richiesta HTTPS sincrona. Restituisce una stringa vuota in caso di errore.
String translateText(const String& text, const String& source, const String& target);
