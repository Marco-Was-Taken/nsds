# NSDS 2023 — Contiki-NG Evaluation Lab (*Disconnected Sensing*)

- **Traccia originale**: [`assignment.pdf`](./assignment.pdf)
- **Consegna originale**: [`README.md`](./README.md) (da compilare con `Group number`, membri e max 200 parole)
- **Sorgenti & Config**: [`udp-client.c`](./udp-client.c), [`udp-server.c`](./udp-server.c), [`Makefile`](./Makefile), [`project-conf.h`](./project-conf.h)
- **Scenario COOJA**: [`rpl-udp-cooja.csc`](./rpl-udp-cooja.csc) (1 Server ID 1 + 2 Client ID 2, 3)

---

## Requisiti dell'Esame

1. **Modalità connessa (`NETSTACK_ROUTING.node_is_reachable()`)**:
   - Ogni ~1 minuto il client genera una lettura di temperatura simulata (`get_temperature()`) e la invia al server (DAG root).
   - Il server raccoglie le ultime `MAX_READINGS` (`10`) letture dai client e, ad ogni lettura ricevuta, ricalcola e stampa la media.
2. **Modalità disconnessa (batching locale sul client)**:
   - Se il client è temporaneamente disconnesso dal server (`!NETSTACK_ROUTING.node_is_reachable()` o `!NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)`):
     - Salva localmente fino alle ultime `MAX_READINGS` letture in un buffer circolare locale.
     - Appena la connettività ritorna, invia al server la **media** delle letture accumulate localmente (e svuota/azzera il batch locale!).
   - *Attenzione ai tipi*: la media delle letture può essere `unsigned` (arrotondata/intera, coerente con `unsigned readings[MAX_READINGS]` nello starter del server) oppure `float` se adatti anche il payload del server!

---

## Nota sui Template Originali dell'Archivio `eval-23`

I file `.c` sono stati mantenuti identici all'archivio originale (solo `Makefile` è stato aggiornato e `rpl-udp-cooja.csc` aggiunto perché assente nello zip). Entrambi gli starter contengono placeholder del prof da completare prima di compilare:
1. [`udp-client.c`](./udp-client.c):
   - Riga 60: è presente un carattere `s` finale residuo dopo il commento (`*/s`) che va rimosso.
   - Righe 44 e 56: contengono `// ...` dove implementare il ciclo `etimer` + invio / batching locale.
2. [`udp-server.c`](./udp-server.c):
   - Riga 65: `unsigned reading = // ...` va completato (es. `memcpy(&reading, data, sizeof(reading));` verificando `datalen`).
   - Riga 78: la variabile di ciclo `i` va dichiarata (`uint8_t i;`).
   - Riga 97: `for (i = 0; i < next_reading; i++)` usa `next_reading` (`0`) invece di `MAX_READINGS`.

---

## Come Testare la Disconnessione in COOJA

1. Avvia COOJA e apri `~/contiki-ng/contiki-ng-practice/2023/rpl-udp-cooja.csc`.
2. Attendi che il client ID 2 si connetta al root ID 1 e invii 1–2 letture.
3. **Simula disconnessione**: trascina il mote 2 fuori dal cerchio verde (raggio 50m) del mote 1, attendi 2–3 minuti simulati osservando i log di batching locale su ID 2.
4. **Simula riconnessione**: riporta il mote 2 dentro il raggio di 1; appena RPL riconverge (`node_is_reachable()` torna vero), verifica che ID 2 invii la media delle letture accumulate.

## Comandi Rapidi (WSL2)

```powershell
# Dopo aver completato i placeholder in udp-client.c e udp-server.c
.\contiki-ng\run-contiki.ps1 -Action build -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2023\udp-server.c -Target native
.\contiki-ng\run-contiki.ps1 -Action clean -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2023\udp-server.c -Target native
```
