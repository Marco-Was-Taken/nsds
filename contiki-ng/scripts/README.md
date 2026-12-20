# Script & Configurazioni Rapide COOJA (NSDS)

Flusso semplificato per creare, aprire, modificare, ricaricare e salvare simulazioni COOJA nella VM senza perdere tempo di setup.

---

## Configurazioni nell'IDE (VS Code / Antigravity e IntelliJ IDEA)

Tutte le azioni passano da [`run-contiki.ps1`](../run-contiki.ps1) e sono numerate in ordine di flusso nel pannello **Run & Debug (`F5`)** o in **Tasks** / **Run Configurations**:

| # | Configurazione | Cosa fa |
|---|---|---|
| **1** | **Run COOJA (Current Folder)** | Avvia la VM se spenta, pre-compila in parallelo (`make -j`) e apre direttamente il `.csc` della cartella del file aperto via Java diretto (~2–3s invece di ~25s con `ant`). Se manca un `.csc`, apre COOJA vuoto. |
| **2** | **New & Open COOJA Sim** | Chiede solo 3 parametri (`star` / `tree` / `mqtt`, `cooja` / `sky`, numero client), rileva automaticamente i `.c` nella cartella, genera il `.csc` con path `[CONFIG_DIR]/` e **lo apre subito in COOJA** pronto da modificare e salvare (`Ctrl+S`). |
| **3** | **Run Native (WSL2)** | Test immediato su `TARGET=native` in WSL2 senza accendere la VM (ideale per sintassi, protothreads e timer). |
| **4** | **MQTT Border Router (VM)** | Attende la porta `60001` del Serial Socket Server in COOJA, verifica Mosquitto (`1883`) e avvia `connect-router-cooja`. |
| **5** | **MQTT Subscribe (VM)** | Ascolta tutti i topic (`#`) sul broker Mosquitto locale della VM. *(In VS Code: da `Tasks: Run Task`)* |
| **6** | **Pack Exam Zip** | Verifica `README.md` e i path `[CONFIG_DIR]/` nei `.csc`, pulisce tutti i binari (`obj_*`, `*.cooja`, `*.sky`, log) e crea lo zip piatto `contiking-groupXX.zip`. |
| **7** | **Stop VM** | Spegnimento pulito ACPI della VM a fine sessione. *(In VS Code: da `Tasks: Run Task`)* |

---

## Ciclo veloce Modifica -> Ricarica -> Salva (senza riaprire COOJA)

1. **Modifica il codice `.c` su Windows** (salvataggio istantaneo nella VM via cartella condivisa `~/contiki-ng`).
2. **Nella finestra COOJA premi `Ctrl + R`** (*File -> Reload simulation -> same random seed*): COOJA ricompila solo i file modificati e ricarica la simulazione in 1–2 secondi senza chiudere la finestra.
3. **Modifica topologia / radio / nodi in COOJA** (trascina i mote, aggiungi/rimuovi nodi, cambia *Transmitting range* o *Success ratio*) e premi **`Ctrl + S`** (*File -> Save simulation*): salva direttamente il `.csc` su Windows pronto per Git e per lo zip d'esame.

---

## Script Bash disponibili (`~/contiki-ng/scripts/`)

1. **[`cooja-run.sh`](./cooja-run.sh)** — Pre-compila con `make -j$(nproc)`, imposta `JAVA_HOME` e `DISPLAY=:0`, e avvia COOJA direttamente via `java` (salta `ant run`; usa `--use-ant` solo per forzare `ant`).
2. **[`cooja-new-sim.sh`](./cooja-new-sim.sh)** — Genera un `.csc` (`star`, `tree`, `mqtt`, `cooja` o `sky`) rilevando automaticamente i file `.c` nella cartella del progetto.
3. **[`cooja-mqtt-setup.sh`](./cooja-mqtt-setup.sh)** — Helper per Border Router SLIP (`60001`), Mosquitto (`1883`), `--sub`, `--pub`, `--status` e `--bridge`.
4. **[`exam-pack.sh`](./exam-pack.sh)** — Controlli pre-consegna, pulizia artefatti e creazione di `contiking-groupXX.zip`.

### Comandi rapidi da PowerShell (Windows)

```powershell
# Compila ed esegui localmente in native (WSL2, senza accendere la VM)
.\contiki-ng\run-native.ps1 contiki-ng\contiki-ng-practice\2024\udp-server.c
.\contiki-ng\run-native.ps1 contiki-ng\contiki-ng-practice\2024\udp-server.c -BuildOnly
.\contiki-ng\run-native.ps1 contiki-ng\contiki-ng-practice\2024\udp-server.c -Clean

# Apri la simulazione di una cartella (avvia VM se spenta)
.\contiki-ng\run-contiki.ps1 -Action cooja-run -ProjectDir contiki-ng\contiki-ng-practice\2023

# Crea una nuova simulazione (es. multi-hop tree con 4 client, 20% loss) e aprila subito
.\contiki-ng\run-contiki.ps1 -Action cooja-new -ProjectDir contiki-ng\contiki-ng-exam -Topo tree -Clients 4 -Ratio 0.8 -Open

# MQTT Border Router + monitor topic (in 2 terminali)
.\contiki-ng\run-contiki.ps1 -Action mqtt-connect
.\contiki-ng\run-contiki.ps1 -Action mqtt-sub -Topic "#"

# Pulizia e creazione zip d'esame
.\contiki-ng\run-contiki.ps1 -Action exam-pack -ProjectDir contiki-ng\contiki-ng-exam -Group 07

# Spegni VM
.\contiki-ng\run-contiki.ps1 -Action vm-stop
```
