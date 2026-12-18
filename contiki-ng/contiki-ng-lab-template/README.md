# Contiki-NG Lab & Exam Templates — Indice Rapido

Questa cartella raccoglie **4 template C pronti all'uso** basati sulle API ufficiali di `nsds-contiki-ng` e sulle lezioni del Prof. Luca Mottola:

| Argomento / Scenario | Cartella | API / Concetti Chiave |
| :--- | :--- | :--- |
| **Protothreads & Eventi** | [`01_protothreads_events/`](./01_protothreads_events/) | `PROCESS`, `AUTOSTART_PROCESSES`, `PROCESS_BEGIN`, `PROCESS_PAUSE`, `PROCESS_WAIT_EVENT`, `process_alloc_event`, `process_post` |
| **Timers (`etimer`, `ctimer`, `rtimer`)** | [`02_timers/`](./02_timers/) | `etimer_set` / `etimer_reset`, `ctimer_set` (callback asincrona), `rtimer_init` + `rtimer_set` (preemptive, `RTIMER_NOW()`) |
| **RPL & `simple-udp`** | [`03_rpl_udp/`](./03_rpl_udp/) | `NETSTACK_ROUTING.root_start()`, `node_is_reachable()`, `get_root_ipaddr()`, `simple_udp_register`, `simple_udp_sendto`, `rpl_parent_get_ipaddr` |
| **MQTT Client (`v3.1`)** | [`04_mqtt_client/`](./04_mqtt_client/) | `MODULES += os/net/app-layer/mqtt`, `UIP_CONF_TCP 1`, `mqtt_register`, `mqtt_connect`, `mqtt_subscribe`, `mqtt_publish` (`fd00::1:1883`) |

> **Appunti completi**: consulta [`../notes/ContikiNG_Lecture_Notes.md`](../notes/ContikiNG_Lecture_Notes.md).

## Come compilare (dentro la VM Ubuntu 16.04 32-bit)

```bash
# 1. Piattaforma native (esecuzione su host/VM)
cd ~/contiki-ng/contiki-ng-lab-template/01_protothreads_events
make TARGET=native
./protothreads_events_template.native

# 2. Piattaforma Sky (cross-compilazione MSP430 dentro la VM; per COOJA motes compilare da dentro COOJA -> Add motes -> Cooja mote)
cd ~/contiki-ng/contiki-ng-lab-template/03_rpl_udp
make TARGET=sky

# 3. Pulizia binari
make TARGET=native clean
make TARGET=sky clean
```
