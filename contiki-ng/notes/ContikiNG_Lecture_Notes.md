# Contiki-NG — Appunti Completi delle Lezioni & Cheatsheet d'Esame (NSDS)

> Basato sulle slide ufficiali del Prof. Luca Mottola (Politecnico di Milano):
> - [`6.0 - Contiki NG Cheat Sheet.pdf`](../lectures/6.0%20-%20Contiki%20NG%20Cheat%20Sheet.pdf) — VM 32-bit, setup condiviso + SSH, `nsds-contiki-ng`, `native`, COOJA, Border Router, Mosquitto
> - [`6.1 - Introduction to IoT Software.pdf`](../lectures/6.1%20-%20Introduction%20to%20IoT%20Software.pdf) — Dispositivi IoT, energia/radio, OS embedded, catena di cross-compilazione
> - [`6.2 - Contiki NG Protothreads.pdf`](../lectures/6.2%20-%20Contiki%20NG%20Protothreads.pdf) — Modelli di concorrenza, Protothreads, local continuations, eventi e API `PROCESS_*`
> - [`6.3 - Contiki NG COOJA.pdf`](../lectures/6.3%20-%20Contiki%20NG%20COOJA.pdf) — Simulatore COOJA, COOJA motes vs Sky/MSPSim motes, modelli wireless (UDGM, Directed Graph, MRM)
> - [`6.4 - Contiki NG Timers.pdf`](../lectures/6.4%20-%20Contiki%20NG%20Timers.pdf) — `timer`, `etimer`, `stimer`, `ctimer` vs `rtimer`
> - [`6.5 - IoT Networking.pdf`](../lectures/6.5%20-%20IoT%20Networking.pdf) — Comunicazioni multi-hop, stack IoT, IEEE 802.15.4, IPv6/6LoWPAN (`fd00::1/64`, `fe80::1/64`), TCP vs UDP, CoAP vs MQTT
> - [`6.6 - Contiki NG RPL.pdf`](../lectures/6.6%20-%20Contiki%20NG%20RPL.pdf) — RPL (DODAG, DIO, DAO, OF0 vs MRHOF, storing vs non-storing) & API `simple-udp`
> - [`6.7 - Contiki NG MQTT.pdf`](../lectures/6.7%20-%20Contiki%20NG%20MQTT.pdf) — RPL Border Router, MQTT v3.1 in Contiki-NG (no QoS 2), API `mqtt_*` e bridging verso `mqtt.neslab.it`

---

## 1. Tabella Decisionale Rapida (Template & API)

| Scenario / Requisito | API / Meccanismo Contiki-NG | Template / Riferimento |
| :--- | :--- | :--- |
| Processo singolo stack & eventi tra processi | `PROCESS`, `AUTOSTART_PROCESSES`, `PROCESS_WAIT_EVENT`, `process_alloc_event`, `process_post`, `process_poll` | [`01_protothreads_events`](../contiki-ng-lab-template/01_protothreads_events/protothreads_events_template.c) |
| Controllo manuale scadenza timer | `struct timer`, `timer_set`, `timer_expired` | `examples/mqtt-demo` |
| Timer che genera evento per un protothread | `struct etimer`, `etimer_set`, `etimer_reset`, `etimer_expired` (o `stimer` per periodi lunghi) | [`02_timers`](../contiki-ng-lab-template/02_timers/timers_template.c) |
| Callback asincrona cooperativa (non preemptive) | `struct ctimer`, `ctimer_set(&ct, interval, cb, data)` | [`02_timers`](../contiki-ng-lab-template/02_timers/timers_template.c) |
| Callback ad alta risoluzione **preemptive** (tempo assoluto) | `rtimer_init()`, `rtimer_set(&rt, RTIMER_NOW() + delta, 0, cb, data)` | [`02_timers`](../contiki-ng-lab-template/02_timers/timers_template.c) |
| Rete RPL + invio pacchetti UDP al root o a un nodo | `NETSTACK_ROUTING.root_start()`, `node_is_reachable()`, `get_root_ipaddr()`, `simple_udp_register`, `simple_udp_sendto` | [`03_rpl_udp`](../contiki-ng-lab-template/03_rpl_udp/) |
| Leggere IPv6 del preferred parent RPL (es. Eval 2024) | `#include "net/routing/rpl-lite/rpl.h"` → `rpl_parent_get_ipaddr(curr_instance.dag.preferred_parent)` + `uip_ipaddr_cmp` / `uip_ipaddr_copy` | [`03_rpl_udp/udp_client_template.c`](../contiki-ng-lab-template/03_rpl_udp/udp_client_template.c) |
| Client MQTT v3.1 (QoS 0 / 1, no QoS 2) | `MODULES += os/net/app-layer/mqtt`, `#define UIP_CONF_TCP 1`, `mqtt_register`, `mqtt_connect`, `mqtt_subscribe`, `mqtt_publish` | [`04_mqtt_client`](../contiki-ng-lab-template/04_mqtt_client/mqtt_client_template.c) |

---

## 2. IoT Software & Architettura (`6.1`)

- I dispositivi IoT sono vincolati su **energia** (a batteria; la **radio** è la voce di consumo dominante: senza duty-cycle ~8 giorni vs ~9 mesi con duty-cycle) e **affidabilità wireless** (link instabili, perdita pacchetti).
- Un OS IoT embedded (Contiki-NG, RIOT, Zephyr, ARM mBed, Apache Mynewt) fornisce HAL/driver, modello di concorrenza, stack di rete e tool di build: **l'applicazione viene cross-compilata e linkata staticamente con l'OS** in un unico binario da flashare sul nodo (o eseguire su `native` / COOJA).

---

## 3. Protothreads (`6.2`)

- **Multi-thread classico**: familiare ma pesante in RAM (ogni thread richiede un proprio stack).
- **Event-driven puro (callback)**: usa un solo stack, ma costringe a scrivere macchine a stati frammentate (*callback hell*).
- **Protothreads** (*"best of both worlds"*): mantengono **semantica sequenziale con un unico stack**, schedulati **cooperativamente** tramite macro C (*local continuations* con `switch(pt->lc)`).

### Trappole critiche dei Protothreads (da esame!)
1. **Variabili locali devono essere `static`** se il loro valore deve sopravvivere a un `PROCESS_WAIT_*()` / `PROCESS_YIELD()` / `PROCESS_PAUSE()`: quando il protothread riparte dal `case:` corrispondente, lo stack frame precedente non esiste più!
2. **MAI mettere uno `switch (...)` dentro `PROCESS_THREAD(...)`**: collide con lo `switch(pt->lc)` espanso da `PROCESS_BEGIN()`. Sposta gli `switch` in funzioni helper esterne (come fa `mqtt-demo.c` con `state_machine()`).
3. **Scheduling cooperativo**: un loop `while(1)` senza `PROCESS_WAIT_*` / `PROCESS_YIELD` / `PROCESS_PAUSE` blocca tutti gli altri protothread sull'MCU.

### Primitive principali
- `PROCESS(name, "str");` / `AUTOSTART_PROCESSES(&name);`
- `PROCESS_BEGIN();` ... `PROCESS_END();`
- `PROCESS_WAIT_EVENT();` / `PROCESS_WAIT_EVENT_UNTIL(cond);`
- `PROCESS_PAUSE();` — cede il controllo e viene rischedulato immediatamente al turno successivo.
- `PROCESS_YIELD();` — rilascia il controllo fino al prossimo evento qualsiasi.
- `process_alloc_event()` + `process_post(&target_proc, ev, data)` — scambio eventi asincroni con payload tra protothread.
- `process_poll(&target_proc)` — invia `PROCESS_EVENT_POLL` (prioritario) a un processo.
- `PROCESS_EXIT();` / `process_exit(&target_proc);` — termina se stesso o un altro protothread.

---

## 4. Timers (`6.4`)

| Tipo | Meccanismo | Semantica temporale | Risoluzione / Uso tipico |
| :--- | :--- | :--- | :--- |
| `timer` | Polling manuale (`timer_expired`) | Relativo (`CLOCK_SECOND`) | Check esplicito dentro loop/funzioni |
| `etimer` | Evento al protothread (`PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et))`) | Relativo (`CLOCK_SECOND`) | Scheduling periodico standard nei protothread |
| `stimer` | Come `etimer` ma in secondi | Relativo (secondi) | Intervalli lunghi (minuti/ore) senza overflow |
| `ctimer` | Callback asincrona **non preemptive** | Relativo (`CLOCK_SECOND`) | Qualsiasi funzione già in esecuzione termina prima della callback |
| `rtimer` | Callback **preemptive** (*"execute now"*) | **Assoluto** (`RTIMER_NOW() + ...`, `RTIMER_SECOND`) | Richiede `rtimer_init()`; interrompe protothread/funzioni correnti |

---

## 5. Simulatore COOJA (`6.3`)

- **Scenari (`.csc`)**: fissano tipo/numero/posizione dei nodi, **random seed** (per test pseudo-deterministici ripetibili) e modello di canale radio.
- **Tipi di nodo**:
  - **COOJA motes**: processi C collegati alla JVM tramite **JNI**; hanno interfaccia di rete (a differenza di `native`), **la computazione locale ha tempo di simulazione zero** → molto veloci, ma non catturano bug dipendenti dalla durata della CPU.
  - **Sky motes** (e piattaforme TI MSP430 emulate da **MSPSim**): emulano ogni singola istruzione binaria in modo time-accurate → molto fedeli ma più lenti (motivo per cui la VM del corso è 32-bit).
- **Modelli di propagazione wireless**:
  - **UDGM – Constant Loss (CL-UDGM)**: range di comunicazione (probabilità TX/RX costante) e range di interferenza.
  - **UDGM – Distance Loss (Standard UDGM)**: come CL-UDGM, ma la potenza ricevuta decresce con la distanza.
  - **Directed Graph (DGRM)**: link diretti configurabili senza interferenze esterne / terminali nascosti.
  - **Multi-path Raytracer (MRM)**: modella ostacoli e riflessioni; accurato ma lento.

---

## 6. IoT Networking, 6LoWPAN & RPL (`6.5`, `6.6`)

### Stack di protocolli nel corso
- **Fisico / MAC**: IEEE `802.15.4` (CSMA di default in Contiki-NG).
- **Rete / Adattamento**: `IPv6` + `6LoWPAN` (compressione header, frammentazione, neighbor discovery).
  - Prefisso globale/routing di default: **`fd00::1/64`**
  - Prefisso link-local: **`fe80::1/64`** (Interface ID generato dal MAC via EUI-64 o DHCPv6).
- **Routing (`RPL` — RFC 6550)**:
  - Costruisce un **DODAG** (*Destination-Oriented Directed Acyclic Graph*) radicato sul root (`NETSTACK_ROUTING.root_start()`).
  - **DIO** (*DODAG Information Object*): propagati **verso il basso** dal root; permettono a ogni nodo di scegliere il **preferred parent** (e backup parent) secondo la **Objective Function**:
    - **OF0**: sceglie un parent *"abbastanza buono"* (semplice, ma può creare rotte instabili/subottime).
    - **MRHOF** (default): minimizza il rank applicando **isteresi** per evitare oscillazioni continue (*parent flipping*).
  - **DAO** (*Destination Advertisement Object*): inviati **verso l'alto** per abilitare traffico *one-to-many* e *one-to-one*:
    - **Storing mode**: i nodi intermedi mantengono tabelle di routing locali (percorsi scorciatoia al primo antenato comune, più RAM).
    - **Non-storing mode** (`rpl-lite`, default in Contiki-NG): solo il root conosce la topologia completa (meno RAM sui nodi).
- **Trasporto**:
  - **UDP** preferito su multi-hop wireless; API `simple-udp` (`simple_udp_register`, `simple_udp_sendto`).
  - **TCP** costoso su reti multi-hop (il congestion control scambia perdite wireless per congestione e rallenta), ma necessario per **MQTT** e **HTTP**.

---

## 7. Border Router & MQTT in Contiki-NG (`6.7`, `6.0`)

- **RPL Border Router** (`examples/rpl-border-router`): fa da ponte tra la rete 6LoWPAN/RPL (`fd00::/64`) e IPv6/IPv4 esterno dell'host/VM, fungendo anche da root dell'albero RPL.
  - In COOJA: distribuire `border-router.c` come **COOJA mote**, aprire *Mote tools → Serial Socket (SERVER)*, avviare la simulazione a **100% (real time)** e lanciare `make TARGET=cooja connect-router-cooja` (da `examples/rpl-border-router`) sulla VM.
- **MQTT in Contiki-NG**:
  - Conforme a **MQTT v3.1**; supporta QoS 0 e QoS 1 (**NON supporta QoS 2**).
  - Richiede nel `Makefile`: `MODULES += os/net/app-layer/mqtt` e in `project-conf.h`: `#define UIP_CONF_TCP 1`.
  - API principali: `mqtt_register(...)`, `mqtt_connect(...)`, `mqtt_subscribe(...)`, `mqtt_publish(...)`, più callback `mqtt_event_callback_t` (`MQTT_EVENT_CONNECTED`, `MQTT_EVENT_DISCONNECTED`, `MQTT_EVENT_PUBLISH`, `MQTT_EVENT_SUBACK`, `MQTT_EVENT_PUBACK`).
  - Sulla VM del corso il broker **Mosquitto** gira automaticamente al boot su tutti gli IP incluso `fd00::1:1883` e può fare bridge verso `mqtt.neslab.it:3200`.

---

## 8. Regole di Consegna Evaluation Lab (da `eval-24/assignment.pdf`)

1. Compila `README.md` con **Group number**, **nomi membri** e **descrizione max 200 parole**.
2. Includi nella root dello zip (senza sottocartelle extra): `README.md`, tutti i `.c` / `.h` / `Makefile`, e lo scenario `.csc` di test in COOJA.
3. **Rimuovi tutti i file binari/compilati** (`make TARGET=native clean` / `make TARGET=sky clean` e rimozione di eventuali `build/`, `obj_*/`, `*.cooja`) prima di creare `contiking-groupXX.zip`.
