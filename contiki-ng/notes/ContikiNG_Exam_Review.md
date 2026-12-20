# Contiki-NG — Guida al Ripasso d'Esame (NSDS)

Guida operativa per il ripasso dell'Evaluation Lab di **Contiki-NG** basata sulle slide ufficiali (`6.0–6.7`), sugli esercizi di laboratorio ([`labs/`](../contiki-ng-practice/labs/README.md)) e sulle tracce degli anni passati (**2022, 2023, 2024, 2025**).

---

## 1. Mappa Rapida degli Argomenti (Slide `6.1`–`6.7`)

### Architettura & Cross-compilazione (`6.1`)
- Dispositivi IoT limitati su **energia** (la radio domina il consumo → serve duty-cycle) e **rete wireless** (link instabili).
- L'applicazione C viene **compilata e linkata staticamente** con l'OS Contiki-NG in un unico firmware (`.native`, `.cooja`, `.sky`).

### Protothreads (`6.2`)
- Uniscono **semantica sequenziale** e **singolo stack** (bassa RAM), schedulati **cooperativamente** tramite macro C (`switch(pt->lc)` *local continuations*).
- **Regole obbligatorie**:
  1. Variabili locali che devono sopravvivere a `PROCESS_WAIT_*` / `PROCESS_YIELD` / `PROCESS_PAUSE` → **dichiarale `static`**.
  2. **Mai mettere `switch (...)` dentro `PROCESS_THREAD(...)`**: entra in conflitto con lo `switch(pt->lc)` di `PROCESS_BEGIN()`. Sposta gli `switch` in funzioni helper esterne.
  3. Non bloccare la CPU in loop senza `PROCESS_WAIT_*` / `PROCESS_PAUSE()` / `PROCESS_YIELD()`.
- **Comunicazione tra processi**:
  - `ev = process_alloc_event();` + `process_post(&target, ev, data);` (asincrono con puntatore `data` — attenzione che il dato puntato sia `static`/globale, non sullo stack!).
  - `process_poll(&target);` (invia `PROCESS_EVENT_POLL` prioritario, sicuro anche da callback asincrone / `rtimer` / `udp_rx_callback`).

### Timers (`6.4`)
| Timer | Funzionamento | Tempo / API | Uso tipico d'esame |
| :--- | :--- | :--- | :--- |
| `timer` | Polling manuale (`timer_expired(&t)`) | Relativo (`CLOCK_SECOND`) | Check espliciti dentro funzioni |
| `etimer` | Genera `PROCESS_EVENT_TIMER` al protothread | Relativo (`etimer_set` / `etimer_reset`) | Invii periodici (`60 * CLOCK_SECOND`), stampa ogni minuto, staggering |
| `stimer` | Come `etimer` in **secondi** | Relativo (secondi) | Intervalli lunghi (minuti/ore) senza overflow |
| `ctimer` | Callback asincrona **cooperativa** (non preemptive) | Relativo (`ctimer_set`, `ctimer_stop`) | **Timeout asincroni** fuori dal protothread (es. unlock dopo `5 * CLOCK_SECOND` nel 2025!) |
| `rtimer` | Callback **preemptive** (*execute now*) | **Assoluto** (`rtimer_init()`, `RTIMER_NOW() + ...`, `RTIMER_SECOND`) | Timing hardware ad alta precisione |

### Simulatore COOJA (`6.3`)
- **COOJA motes**: processi C collegati via JNI alla JVM; **hanno stack di rete**, computazione locale a **tempo simulato zero** (molto veloci, usati in tutti gli esami `2022–2025`).
- **Sky motes** (MSP430 + MSPSim): emulazione istruzione per istruzione time-accurate, molto più lenta.
- **Modelli radio**:
  - `CL-UDGM`: range TX/RX con perdita costante + range interferenza.
  - `Standard UDGM` (default): potenza decresce con la distanza.
  - `Directed Graph (DGRM)`: link diretti senza interferenza/hidden terminal (simile a rete cablata).
  - `MRM` (Multi-path Raytracer): ostacoli e riflessioni, molto lento.

### 6LoWPAN, RPL & `simple-udp` (`6.5`, `6.6`)
- Stack: `IEEE 802.15.4` (CSMA) → `IPv6 / 6LoWPAN` (`fd00::1/64` globale, `fe80::1/64` link-local) → `RPL` → `UDP` (preferito multi-hop) o `TCP` (costoso su multi-hop per congestion control, necessario per MQTT).
- **RPL**:
  - **DODAG** radicato al root (`NETSTACK_ROUTING.root_start()`).
  - **DIO** (verso il basso): scelgono **preferred parent** e backup secondo **OF0** (semplice, può oscillare) o **MRHOF** (default, rank minimo + **isteresi**).
  - **DAO** (verso l'alto): abilitano rotte verso i nodi (`storing mode` = tabelle sui nodi intermedi, shortcut al common parent; `non-storing mode` / `rpl-lite` = default, solo il root conosce le rotte).

### Border Router & MQTT (`6.7`, `6.0`)
- Border Router (`examples/rpl-border-router`): ponte tra 6LoWPAN (`fd00::/64`) e IPv6/IPv4 host (`make TARGET=cooja connect-router-cooja` con Serial Socket SERVER in COOJA a velocità 100%).
- **MQTT Contiki-NG**: v3.1, supporta **QoS 0 e QoS 1 (NO QoS 2)**. Richiede `MODULES += os/net/app-layer/mqtt` nel `Makefile` e `#define UIP_CONF_TCP 1` in `project-conf.h`. Broker Mosquitto sulla VM in ascolto su `fd00::1:1883`.

---

## 2. Confronto dei Temi d'Esame Passati (`2022`, `2023`, `2024`, `2025`)

| Anno | Tema | Ruolo Server (Root) | Ruolo Client | Pattern / Sfida Principale |
| :--- | :--- | :--- | :--- | :--- |
| **[2022](../contiki-ng-practice/2022/)** | *Simple Sensing Application* | Buffer circolare ultime `MAX_READINGS`, media, elenco client noti, invio alert se `avg > ALERT_THRESHOLD` | Invia `get_temperature()` ogni ~60s; logga alert | **Outgoing queue = 1**: non puoi chiamare `simple_udp_sendto()` in loop back-to-back → serve `udp_alert_process` + `etimer` di stagger + `process_poll` |
| **[2023](../contiki-ng-practice/2023/)** | *Disconnected Sensing* | Buffer circolare ultime `MAX_READINGS`, calcola e logga media ad ogni lettura ricevuta | Invia `get_temperature()` ogni ~60s se connesso; se disconnesso accumula localmente fino a `MAX_READINGS` e alla riconnessione invia la media | Rilevamento disconnessione/riconnessione via `NETSTACK_ROUTING.node_is_reachable()` + buffer circolare locale client e reset del batch dopo invio |
| **[2024](../contiki-ng-practice/2024/)** | *Simple RPL Monitor* | Tabella `(client, parent, last_seen)`, stampa topologia ogni 60s, rimuove client silenti da ≥ 3 min | Invia ogni ~60s l'ID/IPv6 del `preferred_parent` al root | `rpl_parent_get_ipaddr(curr_instance.dag.preferred_parent)` (con check `!= NULL`), gestione timeout 180s, attenzione a `fe80::` vs `fd00::` |
| **[2025](../contiki-ng-practice/2025/)** | *Network Data Structure* | Mantiene un `int` + stato lock (`owner`, `ctimer` 5s); gestisce `lock`, `write(v)`, `read` | Due client (`node_id` 2 e 3) con sequenze deterministiche diverse per testare tutti i casi | Macchina a stati server con `ctimer` (timeout 5s cancellato su `write` valida) + confronto `uip_ipaddr_cmp(&lock_owner, sender_addr)` |

---

## 3. Le 8 Trappole Classiche d'Esame (e Come Evitarle)

1. **`uip_ipaddr_cmp(&a, &b)` ritorna `1` se UGUALI, `0` se DIVERSI!**
   È l'opposto di `memcmp`/`strcmp`. Scrivi sempre `if(uip_ipaddr_cmp(&a, &b))` per "sono uguali", e `if(!uip_ipaddr_cmp(&a, &b))` per "sono diversi".
2. **Invii UDP consecutivi (`simple_udp_sendto` in loop)**:
   La coda di uscita ha dimensione 1: inviare a N client dentro lo stesso turno di `udp_rx_callback` fa perdere i pacchetti successivi al primo. Usa un processo dedicato o un `ctimer`/`etimer` con un piccolo intervallo (es. `2–4 * CLOCK_SECOND` o `random_rand() % ALERT_INTERVAL`).
3. **`PROCESS_WAIT_*` dentro callback (`udp_rx_callback`, `ctimer_callback`)**:
   Le callback sono normali funzioni C, **non** protothread! Se ti serve attendere un timer dopo la ricezione di un pacchetto, aggiorna una variabile globale/statica e chiama `process_poll(&my_process);`.
4. **`static` nel posto sbagliato**:
   - Dentro `PROCESS_THREAD(...)`: **OBBLIGATORIO** (`static struct etimer et;`, `static int step;`) per non perdere lo stato al `PROCESS_WAIT_*`.
   - Dentro `udp_rx_callback(...)`: **EVITALO** per flag di ricerca come `uint8_t found = 0;` — se è `static`, alla seconda chiamata resta `1`!
5. **`rpl_parent_get_ipaddr` e prefissi IPv6**:
   - Controlla sempre `if(curr_instance.dag.preferred_parent != NULL)` prima di chiamare `rpl_parent_get_ipaddr(...)`, e controlla che il puntatore ritornato non sia `NULL`.
   - `rpl_parent_get_ipaddr` ritorna un indirizzo **link-local (`fe80::...`)**, mentre `sender_addr` in `udp_rx_callback` è **globale (`fd00::...`)**. Su COOJA motes, l'ID numerico del nodo corrisponde agli ultimi byte (`addr->u8[15]`, o `(addr->u8[14] << 8) | addr->u8[15]`).
6. **Serializzazione sicura dei messaggi UDP**:
   Usa `typedef struct __attribute__((packed)) { ... } msg_t;` con tipi a dimensione fissa (`uint8_t`, `int32_t`), verifica `if(datalen != sizeof(msg_t)) return;`, e usa `memcpy(&msg, data, sizeof(msg));` al posto di cast diretti `*(int *)data` (rischio unaligned access su MCU!).
7. **`PROCESS_WAIT_EVENT_UNTIL(cond)`**:
   La condizione viene rivalutata a **qualunque** evento ricevuto dal processo. Se aspetti un flag booleano (`alert == 1`), ricordati di azzerarlo (`alert = 0`) prima o alla fine del lavoro; se aspetti un timer, chiama `etimer_reset(&et)` o `etimer_set(&et, ...)`.
8. **Consegna pulita (`contiking-groupXX.zip`)**:
   Esegui `make clean` (e verifica che non ci siano `obj_*/`, `*.native`, `*.cooja`, `*.sky`, `COOJA.log`), compila `README.md` (max 200 parole), salva il `.csc` con percorsi validi (`[CONFIG_DIR]/...`), e zippa **senza sottocartelle**.

---

## 4. Mini-Quiz di Verifica (Clicca per la Risposta)

<details>
<summary><strong>1. Cosa succede se dichiari <code>int count = 0;</code> (non static) prima di <code>PROCESS_WAIT_EVENT_UNTIL(...)</code>?</strong></summary>
Ogni volta che il protothread riprende dopo il yield, la funzione <code>PROCESS_THREAD</code> viene rieseguita dall'inizio e salta al <code>case</code> corrispondente tramite <code>switch(pt->lc)</code>: la variabile automatica viene reinizializzata a <code>0</code> (o ha valore indefinito sullo stack). Va dichiarata <code>static</code>.
</details>

<details>
<summary><strong>2. Perché in Contiki-NG MQTT non puoi mettere <code>switch(state)</code> dentro <code>PROCESS_THREAD</code>?</strong></summary>
Perché <code>PROCESS_BEGIN()</code> apre uno <code>switch(pt->lc)</code> per implementare le local continuations: un altro <code>switch</code> all'interno catturerebbe i <code>case:</code> generati dai <code>PROCESS_WAIT_*</code>. La state machine va messa in una funzione helper separata.
</details>

<details>
<summary><strong>3. Che differenza c'è tra <code>ctimer</code> e <code>rtimer</code>?</strong></summary>
<code>ctimer</code> usa tempo relativo in tick di clock (<code>CLOCK_SECOND</code>) ed esegue la callback in modo <strong>cooperativo</strong> (attende che l'eventuale codice corrente termini). <code>rtimer</code> usa tempo <strong>assoluto</strong> ad alta risoluzione (<code>RTIMER_NOW() + delta</code>, richiede <code>rtimer_init()</code>) e <strong>preempta</strong> l'esecuzione corrente.
</details>

<details>
<summary><strong>4. Perché nel tema 2022 il server non può inviare gli alert a tutti i client con un semplice <code>for</code> dentro <code>udp_rx_callback</code>?</strong></summary>
Perché la coda in uscita di <code>simple_udp_sendto</code> ha dimensione <strong>1</strong>: chiamate back-to-back sovrascrivono/droppano i pacchetti prima che vengano trasmessi. Serve un invio scaglionato nel tempo con un timer (<code>etimer</code> + <code>process_poll</code> o <code>ctimer</code>).
</details>

<details>
<summary><strong>5. Nel tema 2024, se vuoi sapere se il client A ha come parent il client B confrontando <code>sender_addr</code> di B con il <code>parent_ip</code> inviato da A, perché <code>uip_ipaddr_cmp</code> fallisce?</strong></summary>
Perché <code>sender_addr</code> ha prefisso globale <code>fd00::/64</code>, mentre <code>rpl_parent_get_ipaddr(...)</code> restituisce l'indirizzo link-local <code>fe80::/64</code> dalla neighbor table. I primi 64 bit differiscono anche se l'Interface ID (ultimi 8 byte, <code>u8[8..15]</code>) è identico.
</details>
