# StackChanBaseHome

Dashboard per Stack-chan con CoreS3. Il sensore capacitivo esterno passa da meteo a notizie ANSA, partite di oggi, indirizzi IP e Sfera magica. Nelle notizie e nelle partite, tocca la metà destra del display per avanzare o quella sinistra per tornare indietro. Il pulsante di accensione attiva e disattiva i LED.

Nella **Sfera magica**, pensa a una domanda a cui si possa rispondere con un sì o un no e tocca un punto qualsiasi del display. La sfera si agita per 1,5 secondi, poi lo StackChan richiede una risposta casuale a [Eight Ball](https://www.eightballapi.com/playground) e la traduce in italiano. La domanda resta privata. Dopo la risposta o un errore, tocca una volta per tornare a «Pensa a una domanda». Tocca di nuovo per avviare la prossima estrazione. I tocchi durante l'animazione vengono ignorati.

## Configurazione

Installa il core M5Stack ESP32 e le librerie M5StackChan e ArduinoJson 7 con le relative dipendenze. Seleziona M5Stack CoreS3. Il progetto usa il fuso orario italiano.

Crea `secrets.h` accanto allo sketch usando questo esempio. Il file è escluso da Git.

```cpp
#pragma once
#define SECRET_WIFI_SSID "nome-rete"
#define SECRET_WIFI_PASS "password"
#define SECRET_LATITUDE 41.9028
#define SECRET_LONGITUDE 12.4964
#define SECRET_LOCNAME "Roma"
#define SECRET_FOOTBALL_API_KEY "token-football-data.org"
```

Per compilare dalla cartella del progetto con Arduino CLI e il core M5Stack ESP32 3.3.9, esegui

```sh
arduino-cli compile --fqbn m5stack:esp32:m5stack_cores3 .
```

## Struttura

- `StackChanBaseHome.ino` inizializza il dispositivo e gestisce gli input. Solo la schermata attiva scarica i dati. Salvo la Sfera magica, il caricamento avviene al primo accesso e poi ogni minuto. Anche dopo un errore il nuovo tentativo rispetta questo intervallo.
- `Screen.h` e `Screen.cpp` definiscono le operazioni comuni e il formato dell'ora dell'ultimo aggiornamento riuscito.
- `WeatherScreen.cpp`, `NewsScreen.cpp`, `FootballScreen.cpp`, `IpScreen.cpp` e `EightBallScreen.cpp` contengono i dati privati, il caricamento e il disegno di ciascuna schermata.
- `AppNetwork` gestisce Wi-Fi, orologio e configurazione HTTP. `Display` gestisce elementi grafici condivisi, batteria e LED.
- `config.h` raccoglie intervalli e limiti di memoria e visualizzazione.

Per aggiungere una schermata, definisci un oggetto `Screen` nel suo modulo, dichiaralo in `Screen.h` e inseriscilo in `screens` nello sketch. Usa `nullptr` come terzo campo se la schermata non ha pagine da sfogliare.

## Verifica su dispositivo

1. Avvia con Wi-Fi attivo e verifica che appaiano meteo e ora locale.
2. Visita le cinque schermate e verifica il ritorno al meteo. Sfoglia notizie e partite in entrambe le direzioni oltre la prima e l'ultima pagina.
3. Controlla che il pulsante disattivi i LED anche durante il cambio di schermata e che la batteria venga ridisegnata.
4. Avvia senza Wi-Fi e controlla che, scaduto il timeout, il dispositivo accetti ancora i tocchi.
