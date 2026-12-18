# NSDS 2024 — Contiki-NG Evaluation Lab (*A Simple RPL Monitor*)

- **Traccia originale**: [`assignment.pdf`](./assignment.pdf)
- **Consegna originale**: [`README.md`](./README.md) (da compilare con `Group number`, membri e max 200 parole)
- **Starter pronti (da `examples/rpl-udp`)**: [`udp-client.c`](./udp-client.c), [`udp-server.c`](./udp-server.c), [`Makefile`](./Makefile), [`project-conf.h`](./project-conf.h)
- **Scenario COOJA**: [`rpl-udp-cooja.csc`](./rpl-udp-cooja.csc) (topologia multi-hop a 2 livelli: `1 -> {2, 3}`, `2 -> {4, 5}`, `3 -> {6, 7}`)

---

## Requisiti dell'Esame

1. **Client (`udp-client.c`)**:
   - Ogni ~1 minuto invia al root (monitor) un messaggio UDP contenente l'ID/indirizzo del proprio **preferred parent** RPL.
   - API suggerite dalla traccia:
     - `#include "net/routing/rpl-lite/rpl.h"`
     - `rpl_parent_get_ipaddr(curr_instance.dag.preferred_parent)` (verifica sempre che `preferred_parent != NULL` e il puntatore restituito `!= NULL`!)
2. **Server / Monitor (`udp-server.c`)**:
   - Avvia il DAG root (`NETSTACK_ROUTING.root_start()`).
   - Memorizza la mappa `(client -> parent, ultimo timestamp)` finché viene periodicamente rinfrescata dai client.
   - Stampa la topologia memorizzata **ogni 1 minuto** (usando un `etimer` nel `PROCESS_THREAD` del server).
   - Se l'albero RPL cambia (un client cambia parent) o arrivano nuovi nodi, aggiorna la tabella.
   - Se un client UDP **non si fa sentire per almeno 3 minuti consecutivi**, lo **rimuove** dal monitor.
3. **Dettaglio tecnico importante (IPv6 link-local vs global)**:
   - `sender_addr` in `udp_rx_callback` ha prefisso globale `fd00::...` (es. `fd00::202:2:2:2` per mote ID 2).
   - `rpl_parent_get_ipaddr(...)` legge dalla neighbor table e restituisce l'indirizzo **link-local** `fe80::...` (es. `fe80::201:1:1:1` per mote ID 1).
   - Per confrontare due parent o due client dello stesso tipo usa `uip_ipaddr_cmp(&a, &b)` (restituisce `1` se uguali, `0` se diversi!). Se vuoi stampare/ricavare l'ID numerico del nodo in COOJA, l'ultimo byte `addr->u8[15]` (o `u8[14..15]`) coincide con l'ID mote.

---

## Come Testare in COOJA

1. Avvia la VM e lancia COOJA (`.\contiki-ng\run-contiki.ps1 -Action cooja`).
2. Apri `~/contiki-ng/contiki-ng-practice/2024/rpl-udp-cooja.csc`.
3. Avvia la simulazione: i nodi `4, 5` passeranno da `2` e `6, 7` da `3`.
4. **Test cambio albero**: trascina il mote `5` verso il mote `3` (fuori dal range 50m di `2`) e osserva il cambio parent sul monitor.
5. **Test rimozione timeout (3+ min)**: fai *Right click → Remove mote* (o allontana fuori range) un client e attendi 3 minuti simulati per verificarne la rimozione.

## Comandi Rapidi (WSL2)

```powershell
.\contiki-ng\run-contiki.ps1 -Action build -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2024\udp-server.c -Target native
.\contiki-ng\run-contiki.ps1 -Action clean -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2024\udp-server.c -Target native
```
