# Direttive per StackChanBaseHome

Queste istruzioni valgono per tutto il repository. Il prodotto è uno StackChan
con M5Stack CoreS3. Il firmware usa Arduino, M5StackChan e ArduinoJson 7.

## Compilazione e dispositivo

- Non compilare il progetto. Dopo le modifiche, la compilazione spetta sempre
  all'utente. Il comando nel README è destinato all'utente.
- Evita anche verifiche, test e script che avviano una compilazione indiretta.
- Non caricare firmware, cancellare la memoria o riavviare il dispositivo
  senza una richiesta esplicita. Non modificare gli artefatti in `build/`.

## Metodo di lavoro

- Comunica in italiano. Segui lo stile del codice esistente e mantieni in
  italiano i testi dell'interfaccia e la documentazione.
- Controlla lo stato di Git prima di intervenire. Preserva le modifiche
  dell'utente, inclusi i file nuovi e le eliminazioni già presenti.
- Limita le modifiche alla richiesta. Evita riformattazioni estranee e
  riutilizza le librerie e le funzioni comuni già disponibili.
- Mantieni credenziali, token e dati di posizione in `secrets.h`, escluso da
  Git. Non riportarne i valori in log, risposte, esempi o file versionati.
- Aggiorna il README quando cambiano configurazione, dipendenze o comandi
  del dispositivo.

## Firmware

- Mantieni inizializzazione, input e ciclo principale in `StackChanBaseHome.ino`.
  Usa `AppNetwork` per la rete, `Display` per la grafica comune e `config.h`
  per intervalli e limiti condivisi.
- Per ogni nuova schermata, definisci un oggetto `Screen` nel relativo modulo,
  dichiaralo in `Screen.h` e registralo in `screens`. Se non ha pagine,
  imposta `navigate` a `nullptr`. Separa il recupero dei dati dal disegno.
- Salvo modifiche richieste, conserva il cambio schermata tramite sensore
  capacitivo e la navigazione tramite le due metà del touchscreen.
- Aggiorna solo la schermata attiva. Rispetta l'intervallo anche dopo un
  errore e registra l'ora di aggiornamento solo in caso di successo.
- Mantieni reattivo il ciclo principale. Evita attese prolungate, limita
  i tentativi di rete e usa differenze tra valori unsigned di `millis()`
  per gestire il ritorno a zero del contatore.
- Controlla dimensioni dei buffer, indici e risposte incomplete. Gestisci
  liste vuote prima di chiamare `nextIndex` e limita l'uso di memoria.

## Verifica e consegna

- Senza compilare, rileggi le modifiche e controlla i file nuovi, le firme
  delle funzioni, gli include e i punti di chiamata coinvolti. Usa
  `git diff --check` sui file tracciati modificati.
- Riassumi le modifiche e i controlli svolti. Indica che la compilazione
  resta all'utente e, quando utile, suggerisci prove mirate sullo StackChan.
