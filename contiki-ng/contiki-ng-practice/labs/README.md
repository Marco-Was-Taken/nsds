# Contiki-NG Lab Exercises (1/2 & 2/2)

Template base per rifare i **4 esercizi di laboratorio** delle slide *Contiki-NG Lab Exercises (1/2)* e *(2/2)*.

---

## 📁 Elenco Esercizi

| # | Cartella | Target di Test | Consegna | File |
| :--- | :--- | :--- | :--- | :--- |
| **1** | [`ex1_producer_consumer/`](./ex1_producer_consumer/) | `native` (WSL2) | [`Contiki NG Lab 1 of 2.pdf`](./ex1_producer_consumer/Contiki%20NG%20Lab%201%20of%202.pdf) | [`producer_consumer.c`](./ex1_producer_consumer/producer_consumer.c) |
| **2** | [`ex2_timers_sync/`](./ex2_timers_sync/) | COOJA (`Sky mote` / MSPSim) | [`Contiki NG Lab 1 of 2.pdf`](./ex2_timers_sync/Contiki%20NG%20Lab%201%20of%202.pdf) | [`timers_sync.c`](./ex2_timers_sync/timers_sync.c), [`timers-sky.csc`](./ex2_timers_sync/timers-sky.csc) |
| **3** | [`ex3_udp_ping_pong/`](./ex3_udp_ping_pong/) | COOJA | [`Contiki NG Lab 2 of 2.pdf`](./ex3_udp_ping_pong/Contiki%20NG%20Lab%202%20of%202.pdf) | [`udp-client.c`](./ex3_udp_ping_pong/udp-client.c), [`udp-server.c`](./ex3_udp_ping_pong/udp-server.c), [`rpl-udp-loss-cooja.csc`](./ex3_udp_ping_pong/rpl-udp-loss-cooja.csc) |
| **4** | [`ex4_mqtt_random_topic/`](./ex4_mqtt_random_topic/) | COOJA + Border Router + Mosquitto | [`Contiki NG Lab 2 of 2.pdf`](./ex4_mqtt_random_topic/Contiki%20NG%20Lab%202%20of%202.pdf) | [`mqtt_random.c`](./ex4_mqtt_random_topic/mqtt_random.c), [`mqtt-border-cooja.csc`](./ex4_mqtt_random_topic/mqtt-border-cooja.csc) |

---

## ▶️ Comandi Rapidi

```powershell
# Esempio build / run in WSL2 (TARGET=native)
.\contiki-ng\run-contiki.ps1 -Action run -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\labs\ex1_producer_consumer\producer_consumer.c
.\contiki-ng\run-contiki.ps1 -Action clean -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\labs\ex1_producer_consumer\producer_consumer.c -Target native
```
