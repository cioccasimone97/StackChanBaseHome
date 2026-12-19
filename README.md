# StackChanBaseHome

Dashboard per Stack-chan con CoreS3. Il sensore capacitivo esterno passa da meteo a notizie ANSA, partite di oggi, indirizzi IP, Sfera magica, battute di Chuck Norris, Pokédex e Follow Me. Nelle notizie e nelle partite, tocca la metà destra del display per avanzare o quella sinistra per tornare indietro. Il pulsante di accensione attiva e disattiva i LED.

**Follow Me** mostra la camera del CoreS3 a schermo intero. Quando rileva un volto frontale lo evidenzia in verde e muove la testa per centrarlo. Se perde il volto mantiene la posizione. Passando al meteo, la camera si disattiva e la testa torna agli angoli che aveva entrando nella schermata. In caso di errore, esci e rientra per riprovare.

Il rilevamento avviene sul dispositivo, senza identificare la persona o trasmettere immagini. Usa il driver esp_camera del core, la PSRAM e il modello [Pico facefinder v6](https://github.com/nenadmarkus/pico/blob/master/core/facefinder) incluso in `FaceModel.h` (licenza MIT in `Pico-LICENSE.txt`).

Il **Pokédex** mostra al primo accesso un Pokémon casuale tra i numeri nazionali 0001 e 1025. Tocca un punto qualsiasi del display per estrarne uno diverso dal precedente. Il nome italiano arriva da [PokéAPI](https://pokeapi.co/) e l'immagine dal [repository degli sprite](https://github.com/PokeAPI/sprites). Il caricamento richiede il WiFi e può durare alcuni secondi. Dopo un errore, tocca per riprovare. Tornando alla schermata ritrovi l'ultimo risultato senza aggiornamenti automatici.

La schermata **Chuck Norris** scarica una battuta casuale da [chucknorris.io](https://api.chucknorris.io/) al primo accesso e poi ogni minuto mentre è attiva. Invia il testo inglese a MyMemory per tradurlo in italiano. Tocca un punto qualsiasi del display per richiedere subito una nuova battuta, anche dopo un errore. Il minuto riparte da ogni tentativo. Se la battuta occupa più pagine, tieni premuto a destra per avanzare o a sinistra per tornare indietro. In caso di errore, la schermata mostra un avviso fino al prossimo aggiornamento.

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

- `StackChanBaseHome.ino` inizializza il dispositivo e gestisce gli input. Solo la schermata attiva scarica i dati. Salvo la Sfera magica, il Pokédex e Follow Me, il caricamento avviene al primo accesso e poi ogni minuto. Anche dopo un errore il nuovo tentativo automatico rispetta questo intervallo.
- `Screen.h` e `Screen.cpp` definiscono le operazioni comuni e il formato dell'ora dell'ultimo aggiornamento riuscito.
- `WeatherScreen.cpp`, `NewsScreen.cpp`, `FootballScreen.cpp`, `IpScreen.cpp`, `EightBallScreen.cpp`, `ChuckNorrisScreen.cpp`, `PokemonScreen.cpp` e `FollowMeScreen.cpp` contengono i dati privati, il caricamento e il disegno di ciascuna schermata.
- `AppNetwork` gestisce Wi-Fi, orologio e configurazione HTTP. `Display` gestisce elementi grafici condivisi, batteria e LED.
- `config.h` raccoglie intervalli e limiti di memoria e visualizzazione.

Per aggiungere una schermata, definisci un oggetto `Screen` nel suo modulo, dichiaralo in `Screen.h` e inseriscilo in `screens` nello sketch. Usa `nullptr` come terzo campo se la schermata non ha pagine da sfogliare.

## Traduzioni con MyMemory

La Sfera magica invia a [MyMemory](https://mymemory.translated.net/doc/spec.php) la risposta inglese di Eight Ball. Se il servizio non risponde o il testo non entra nella schermata, usa la traduzione locale delle risposte note.

Per tradurre da altre schermate, includi `MyMemory.h` e chiama la funzione durante il recupero dei dati. Conserva il risultato per il disegno.

```cpp
#include "MyMemory.h"

String titolo;

void aggiornaTitolo(const String& originale) {
  titolo = translateText(originale, "en", "it");
  if (!titolo.length()) titolo = originale;
}
```

Gli argomenti sono testo UTF-8 (massimo 500 byte), lingua di origine e lingua di destinazione. La funzione restituisce una stringa vuota in caso di errore. A parità di lingua restituisce il testo originale senza contattare il servizio.

La richiesta è sincrona e può richiedere alcuni secondi. Evita di chiamarla a ogni fotogramma. Il servizio esterno riceve il testo, quindi evita dati riservati. Non serve una chiave per l'uso anonimo. Per verificare il certificato HTTPS il dispositivo usa l'ora di sistema e la radice Amazon Root CA 1 in `MyMemoryCA.h`.

## Verifica su dispositivo

1. Avvia con Wi-Fi attivo e verifica che appaiano meteo e ora locale.
2. Visita le otto schermate e verifica il ritorno al meteo. Nel Pokédex tocca entrambe le metà del display e controlla che immagine, nome e numero cambino insieme. Verifica che la battuta sia in italiano e si aggiorni dopo un minuto. Tocca per richiedere subito una nuova battuta e tieni premuto per sfogliare le battute lunghe. Sfoglia notizie e partite in entrambe le direzioni oltre la prima e l'ultima pagina.
3. Controlla che il pulsante disattivi i LED anche durante il cambio di schermata e che la batteria venga ridisegnata.
4. In Follow Me spostati a destra, a sinistra e in alto. Verifica che il riquadro segua il viso, che la testa lo centri e che al cambio pagina torni alla posizione precedente. Rientra per controllare che la camera riparta.
5. Avvia senza Wi-Fi e controlla che, scaduto il timeout, il dispositivo accetti ancora i tocchi.
