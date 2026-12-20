# NSDS 2022 — Contiki-NG Evaluation Lab (*A Simple Sensing Application*)

- **Traccia originale**: [`assignment.pdf`](./assignment.pdf)
- **Consegna originale**: [`README.md`](./README.md) (da compilare con `Group number`, membri e max 200 parole)
- **Sorgenti & Config**: [`udp-client.c`](./udp-client.c), [`udp-server.c`](./udp-server.c), [`Makefile`](./Makefile), [`project-conf.h`](./project-conf.h)
- **Scenario COOJA**: [`rpl-udp-cooja.csc`](./rpl-udp-cooja.csc) (1 Server ID 1 + 2 Client ID 2, 3)

---

## Requisiti dell'Esame

1. **Client (`udp-client.c`)**:
   - Invia ogni ~1 minuto una lettura di temperatura simulata (`get_temperature()`) al DAG root via `simple_udp_sendto`.
   - Quando riceve un alert dal server, stampa `"Received high temperature alert!"` (già presente nello starter).
2. **Server (`udp-server.c`)**:
   - Mantiene le ultime `MAX_READINGS` (`10`) letture ricevute dai client (buffer circolare).
   - Ad ogni nuova lettura:
     - Registra il mittente se non è già noto (fino a `MAX_RECEIVERS`, senza duplicati e senza sforare l'array).
     - Calcola la media delle letture raccolte.
     - Se `average > ALERT_THRESHOLD` (`19`), notifica **tutti** i client conosciuti con un messaggio di alert.
3. **Vincolo critico — Outgoing Queue = 1**:
   - Chiamate consecutive back-to-back a `simple_udp_sendto(...)` nello stesso istante falliscono perché la coda in uscita ha dimensione **1**.
   - **Soluzione**: usa un processo separato (es. `udp_alert_process` svegliato con `process_poll`) con un `etimer` di staggering tra un invio e il successivo!

---

## Nota sugli Starter Template `2022`

I file [`udp-client.c`](./udp-client.c) e [`udp-server.c`](./udp-server.c) sono stati impostati come template compilabili con `TODO` fedeli alla traccia ([`assignment.pdf`](./assignment.pdf), Slide 6 *"It's Xmas"*):
1. **Già fornito nei template**: `get_temperature()` in `udp-client.c`, raccolta delle ultime `MAX_READINGS` letture e calcolo della media `average` in `udp-server.c`.
2. **Da completare (`TODO`)**: invio periodico della temperatura e log dell'alert in `udp-client.c`; tracciamento dei client noti (`MAX_RECEIVERS`) e invio scaglionato degli alert in `udp-server.c` (`udp_alert_process` + `etimer`).

---

## Comandi Rapidi

```powershell
# Verifica compilazione in WSL2 (dopo aver sistemato udp-server.c)
.\contiki-ng\run-contiki.ps1 -Action build -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2022\udp-server.c -Target native
.\contiki-ng\run-contiki.ps1 -Action clean -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2022\udp-server.c -Target native
```

In **COOJA** (dentro la VM): apri `~/contiki-ng/contiki-ng-practice/2022/rpl-udp-cooja.csc` → `Start` e verifica in *Mote output* i log su ID 1, 2 e 3.
