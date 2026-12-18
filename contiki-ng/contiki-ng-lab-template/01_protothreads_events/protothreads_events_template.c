#include "contiki.h"
#include "sys/etimer.h"

#include <stdio.h>

/*
 * Template 01: Protothreads ed Eventi cooperativi tra processi Contiki-NG
 *
 * REGOLE FONDAMENTALI DEI PROTOTHREADS:
 * 1) Le variabili locali che devono sopravvivere a PROCESS_WAIT_* / PROCESS_YIELD()
 *    DEVONO essere dichiarate `static` (altrimenti vengono reinizializzate al resume).
 * 2) MAI usare `switch(...)` direttamente dentro PROCESS_THREAD(...)
 *    (collisione con la macro switch(pt->lc) delle local continuations):
 *    se serve una state machine, estrarla in una funzione separata.
 */

PROCESS(producer_process, "Producer Process");
PROCESS(consumer_process, "Consumer Process");
AUTOSTART_PROCESSES(&consumer_process, &producer_process);

static process_event_t data_ready_event;
static int shared_seq = 0;

PROCESS_THREAD(producer_process, ev, data)
{
  static struct etimer timer;

  PROCESS_BEGIN();

  /* Cede momentaneamente la CPU così consumer_process può completare l'inizializzazione */
  PROCESS_PAUSE();

  data_ready_event = process_alloc_event();
  etimer_set(&timer, CLOCK_SECOND * 2);

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));

    shared_seq++;
    printf("[Producer] Invio evento # %d al consumer\n", shared_seq);
    process_post(&consumer_process, data_ready_event, &shared_seq);

    etimer_reset(&timer);
  }

  PROCESS_END();
}

PROCESS_THREAD(consumer_process, ev, data)
{
  PROCESS_BEGIN();

  while(1) {
    PROCESS_WAIT_EVENT();

    if(ev == data_ready_event && data != NULL) {
      int value = *(int *)data;
      printf("[Consumer] Ricevuto evento con payload: %d\n", value);
    } else if(ev == PROCESS_EVENT_POLL) {
      printf("[Consumer] Risvegliato via process_poll()\n");
    }
  }

  PROCESS_END();
}
