# NSDS 2025 — Contiki-NG Evaluation Lab (*A Network Data Structure*)

- **Traccia originale**: [`Contiki NG Evaluation 25.pdf`](./Contiki%20NG%20Evaluation%2025.pdf)
- **Consegna originale**: [`README.md`](./README.md) (da compilare con `Group number`, membri e max 200 parole)
- **Starter pronti (da `examples/rpl-udp`)**: [`udp-client.c`](./udp-client.c), [`udp-server.c`](./udp-server.c), [`Makefile`](./Makefile), [`project-conf.h`](./project-conf.h)
- **Scenario COOJA**: [`rpl-udp-cooja.csc`](./rpl-udp-cooja.csc) (1 Server ID 1 + 2 Client ID 2, 3 come richiesto da Slide 6)

---

## Requisiti dell'Esame

Implementare una struttura dati remota sul server (anche un singolo `int`) accessibile via UDP dai client con 3 operazioni:

1. **`lock`**:
   - Acquisisce il lock per il client mittente (`sender_addr`) se la struttura dati non è già lockata.
   - Se la struttura dati è **già lockata**, la nuova richiesta viene ignorata (*nothing happens*).
   - Il lock scade automaticamente dopo **5 secondi** (`5 * CLOCK_SECOND`) se non viene completata una `write`.
2. **`write(value)`**:
   - Possibile **se e solo se** la struttura dati è attualmente **lockata dallo stesso client** che invia la `write` (`uip_ipaddr_cmp(&lock_owner, sender_addr)`).
   - Se valida: aggiorna il valore, **rilascia il lock** (e ferma il timer di timeout) e risponde con successo.
   - Se priva di lock (o lock di un altro client, o lock scaduto): **rifiuta** la scrittura e restituisce un **codice di errore** al client.
3. **`read`**:
   - Sempre permessa **indipendentemente dallo stato del lock**; restituisce il valore corrente al client.

---

## Suggerimenti di Implementazione

- **Timeout di 5 secondi sul server (`ctimer`)**:
  - `struct ctimer lock_timer;`
  - Su `OP_LOCK` valido: `is_locked = 1; uip_ipaddr_copy(&lock_owner, sender_addr); ctimer_set(&lock_timer, 5 * CLOCK_SECOND, lock_timeout_cb, NULL);`
  - Su `OP_WRITE` valido: `ctimer_stop(&lock_timer); is_locked = 0;`
  - Nella callback `lock_timeout_cb(void *ptr)`: `is_locked = 0;` e log esplicito dello sblocco per timeout!
- **Due sequenze di test distinte sui 2 client**:
  - Nello starter `udp-client.c` è già incluso `"sys/node-id.h"` (`node_id` vale `2` e `3` in `rpl-udp-cooja.csc`). Puoi usare `if(node_id == 2) { ... } else { ... }` per eseguire sequenze deterministiche diverse sui due client e testare tutti i casi (write senza lock, lock conteso tra 2 client, lock + write valida, lock + attesa >5s + write fallita, read durante lock).
- **Confronto IPv6**: ricorda che `uip_ipaddr_cmp(&a, &b)` ritorna `1` se gli indirizzi sono **uguali**, `0` se diversi!

---

## Comandi Rapidi (WSL2)

```powershell
.\contiki-ng\run-contiki.ps1 -Action build -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2025\udp-server.c -Target native
.\contiki-ng\run-contiki.ps1 -Action clean -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2025\udp-server.c -Target native
```

In **COOJA** (dentro la VM): apri `~/contiki-ng/contiki-ng-practice/2025/rpl-udp-cooja.csc` → `Start` e verifica in *Mote output* l'intera sequenza di test tra nodo 1, nodo 2 e nodo 3.
